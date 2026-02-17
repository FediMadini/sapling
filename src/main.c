#include <dirent.h>
#include <errno.h>
#include <libgen.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define INDENTATION_SIZE 4 
#define MAX_DIRECTORY_ENTRIES 1000 

#define FOLLOW_SYMBOLIC_LINKS_FLAG "-l"
#define SHOW_HIDDEN_FILES_FLAG "-a"

#define ANSI_ESCAPE_SEQUENCE_FORMAT "\x1b[%dm"

typedef enum {
	ERROR_TEXT_COLOR = 31,
	DIRECTORY_TEXT_COLOR = 32,
	SYMBOLIC_LINK_TEXT_COLOR = 36,
	FILE_TEXT_COLOR = 33,
	DEFAULT_TEXT_COLOR = 39
} ansi_color_code;

typedef struct node_t {
	char *displayed_name;
	char *path;
	struct node_t *children[MAX_DIRECTORY_ENTRIES];
	struct node_t *parent;
	unsigned int children_count;
	ansi_color_code displayed_name_text_color;
} node_t;

typedef struct {
	bool show_hidden_files;
	bool follow_symbolic_links;
} command_flags_t;

void create_directory_tree(node_t *parent, unsigned int level);
void draw_directory_tree_node(node_t *node, unsigned int level, bool is_last_child);

unsigned int DIRECTORY_TREE_DEPTH = 0;
command_flags_t COMMAND_FLAGS = {
	.show_hidden_files = false,
	.follow_symbolic_links = false
};

int main(int argc, char **argv) {
	// assignment can be skipped because the omitted fields are assigned their type's default falsy value
	node_t root = {
		.displayed_name = NULL,
		.path = NULL,
		.parent = NULL,
		.children_count = 0,
		.displayed_name_text_color = DEFAULT_TEXT_COLOR
	};
	for (unsigned int argument_number = 1; argument_number < argc; argument_number++) {
		if (strcmp(*(argv + argument_number), SHOW_HIDDEN_FILES_FLAG) == 0) {
			// this test checks for duplicate arguments, e.g command with duplicates : my-tree -a -a -a
			if (COMMAND_FLAGS.show_hidden_files) {
				fprintf(stderr, "invalid argument: %s flag has been used more than once\n", SHOW_HIDDEN_FILES_FLAG);
				exit(EXIT_FAILURE);
			}
			COMMAND_FLAGS.show_hidden_files = true;
		} else if (strcmp(*(argv + argument_number), FOLLOW_SYMBOLIC_LINKS_FLAG) == 0) {
			if (COMMAND_FLAGS.follow_symbolic_links) {
				fprintf(stderr, "invalid argument: %s flag has been used more than once\n", FOLLOW_SYMBOLIC_LINKS_FLAG);
				exit(EXIT_FAILURE);
			}
			COMMAND_FLAGS.follow_symbolic_links = true;
		} else if (root.path == NULL) {
			char *root_path = *(argv + argument_number);
			root.path = (char *) calloc(strlen(root_path) + 1, sizeof(char));
			if (root.path == NULL) {
				perror("failed to allocate heap memory for root node");
				exit(EXIT_FAILURE);
			}
			strcpy(root.path, root_path);
			char *path_basename = basename(root_path);
			root.displayed_name = (char *) calloc(strlen(path_basename) + 1, sizeof(char));
			if (root.displayed_name == NULL) {
				perror("failed to allocate heap memory for root node");	
				exit(EXIT_FAILURE);
			}
			strcpy(root.displayed_name, path_basename);
		} else {
			fprintf(stderr, "invalid argument: %s\n", *(argv + argument_number));
			exit(EXIT_FAILURE);
		}
	}
	if (root.path == NULL) {
		root.displayed_name = ".";
		root.path = ".";
		root.displayed_name_text_color = DIRECTORY_TEXT_COLOR;
	}
	create_directory_tree(&root, 0);
	draw_directory_tree_node(&root, 0, false);
}

void create_directory_tree(node_t *node, unsigned int level) {
	if (DIRECTORY_TREE_DEPTH < level) {
		DIRECTORY_TREE_DEPTH = level;
	}
	if (node->displayed_name_text_color == DEFAULT_TEXT_COLOR) {
		struct stat stat_buff;
		if (lstat(node->path, &stat_buff) == 0) {
			if (S_ISDIR(stat_buff.st_mode)) {
				node->displayed_name_text_color = DIRECTORY_TEXT_COLOR;	
			} else if (S_ISLNK(stat_buff.st_mode)) {
				node->displayed_name_text_color = SYMBOLIC_LINK_TEXT_COLOR;	
			} else {
				node->displayed_name_text_color = FILE_TEXT_COLOR;	
			}	
		} else {
			node->displayed_name_text_color = ERROR_TEXT_COLOR;
			char *error_cause_message = strerror(errno);
			fprintf(stderr, "failed to obtain information about the file %s: %s\n", node->path, error_cause_message);
		}
	}
	bool skip_open_directory = COMMAND_FLAGS.follow_symbolic_links ? 
		node->displayed_name_text_color != DIRECTORY_TEXT_COLOR &&
		node->displayed_name_text_color != SYMBOLIC_LINK_TEXT_COLOR : 
		node->displayed_name_text_color != DIRECTORY_TEXT_COLOR;
	if (skip_open_directory) {
		return;
	}
	DIR *directory_pointer = opendir(node->path);
	if (directory_pointer == NULL) {
		if (errno != ENOTDIR) {
			node->displayed_name_text_color = ERROR_TEXT_COLOR;
			char *error_cause_message = strerror(errno);
			fprintf(stderr, "failed to open the directory %s: %s\n", node->path, error_cause_message);
		}
		return;
	}
	while (1) {
		if (node->children_count >= MAX_DIRECTORY_ENTRIES) {
			node->displayed_name_text_color = ERROR_TEXT_COLOR;
			fprintf(stderr, "failed to read the full contents of the directory %s: reached max directory entries count\n", node->path);
			break;
		}
		errno = 0;
		struct dirent *directory_entry_pointer = readdir(directory_pointer);
		if (!directory_entry_pointer) {
			// end of the directory stream was not reached 
			if (errno != 0) {
				node->displayed_name_text_color = ERROR_TEXT_COLOR;
				char *error_cause_message = strerror(errno);
				fprintf(stderr, "failed to read the full contents of the directory %s: %s\n", node->path, error_cause_message);
			}
			break;
		}
		if (
			(directory_entry_pointer->d_ino == 0) ||
			(strcmp(directory_entry_pointer->d_name, ".") == 0) ||
			(strcmp(directory_entry_pointer->d_name, "..") == 0) ||
			(!COMMAND_FLAGS.show_hidden_files && *directory_entry_pointer->d_name == '.')
		) {
			continue;
		}
		node_t *node_child_pointer = (node_t*) malloc(sizeof(node_t));
		size_t node_child_name_length = strlen(directory_entry_pointer->d_name) ;
		char* node_child_name = (char*) calloc(node_child_name_length + 1, sizeof(char));
		size_t node_child_path_length = strlen(node->path) + node_child_name_length + 1;
		char* node_child_path = (char*) calloc(node_child_path_length + 1, sizeof(char));
		if (node_child_pointer == NULL || node_child_name == NULL || node_child_path == NULL) {
			perror("failed to allocate heap memory for a new node");
			exit(EXIT_FAILURE);
		}

		strcpy(node_child_name, directory_entry_pointer->d_name);
		strcpy(node_child_path, node->path);
		strcat(node_child_path, "/"); /* linux path seperator */
		strcat(node_child_path, node_child_name);

		*node_child_pointer = (node_t) {
			.displayed_name = node_child_name,
			.path = node_child_path,
			.parent = node,
			.children_count = 0,
			.displayed_name_text_color = DEFAULT_TEXT_COLOR
		};
		
		node->children[(node->children_count)++] = node_child_pointer;
		
		#if defined(_DIRENT_HAVE_D_TYPE) && defined(DT_DIR) && defined(DT_LNK)
			if (directory_entry_pointer->d_type == DT_DIR) {
				node_child_pointer->displayed_name_text_color = DIRECTORY_TEXT_COLOR;	
			} else if (directory_entry_pointer->d_type == DT_LNK) {
				node_child_pointer->displayed_name_text_color = SYMBOLIC_LINK_TEXT_COLOR;	
			} else {
				node_child_pointer->displayed_name_text_color = FILE_TEXT_COLOR;	
			}		
		#endif
		create_directory_tree(node_child_pointer, level + 1);
	}
	closedir(directory_pointer);
}

void draw_directory_tree_node(node_t *node, unsigned int level, bool is_last_child) {
	static char *buff = NULL;
	static char indented_marker[INDENTATION_SIZE + 1] = {0};
	static char symbolic_link_target_path[1000] = {0};
	// only allocate heap memory once
	if (buff == NULL) {
		size_t buff_length = INDENTATION_SIZE * (DIRECTORY_TREE_DEPTH - 1);
		buff = (char *) calloc(buff_length + 1, sizeof(char));
		if (buff == NULL) {
			perror("failed to allocate heap memory for drawing buffer");
		}
	}
	printf("%s%s" ANSI_ESCAPE_SEQUENCE_FORMAT "%s" ANSI_ESCAPE_SEQUENCE_FORMAT,
			buff,
			indented_marker,
			(int) node->displayed_name_text_color,
			node->displayed_name,
			(int) DEFAULT_TEXT_COLOR);

	if (node->displayed_name_text_color == SYMBOLIC_LINK_TEXT_COLOR) {
		size_t number_of_bytes_written = readlink(node->path,
				symbolic_link_target_path,
				sizeof(symbolic_link_target_path));
		if (number_of_bytes_written != -1) {
			symbolic_link_target_path[number_of_bytes_written] = '\0';
			printf("->%s", symbolic_link_target_path);
		}
	}
	putchar('\n');
	char *indented_buff = buff;
	if (level > 0) {
		indented_buff += (level - 1) * INDENTATION_SIZE;
		memset(indented_buff, ' ', INDENTATION_SIZE);
		if (!is_last_child) {
			*indented_buff = '|';
		}
	}
	memset(indented_marker, '_', INDENTATION_SIZE);
	*indented_marker = '|';
	for (unsigned int child_number = 0; child_number < node->children_count; child_number++) {
		draw_directory_tree_node(node->children[child_number], level + 1, child_number == node->children_count - 1);
	}

	if (level > 0) {
		indented_buff[0] = '\0';
	}
}

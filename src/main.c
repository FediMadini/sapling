#include <dirent.h>
#include <errno.h>
#include <libgen.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define INDENTATION_SIZE 4 
#define MAX_DIRECTORY_ENTRIES 6 

#define MAX_COMMAND_ARGUMENTS_COUNT 4
#define FOLLOW_SYMBOLIC_LINKS_FLAG "-l"
#define SHOW_HIDDEN_FILES_FLAG "-a"

#define ANSI_ESCAPE_SEQUENCE_FORMAT "\x1b[%dm"

typedef enum {
	ERROR_TEXT_COLOR = 31,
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



void create_directory_tree(node_t *parent, command_flags_t *command_flags, bool skip_open_dir, unsigned int level);
void draw_directory_tree_without_visual_formatting(node_t *node); 
void draw_directory_tree(node_t *node); 
void draw_directory_tree_node(node_t *node, char *buff, unsigned int level, unsigned int node_number);

unsigned int directory_tree_depth = 0;

int main(int argc, char **argv) {
	if (argc > MAX_COMMAND_ARGUMENTS_COUNT) {
		fputs("invalid argument count", stderr);
		exit(EXIT_FAILURE);
	}
	// assignment can be skipped because the omitted fields are assigned their type's default falsy value
	command_flags_t command_flags = {.show_hidden_files = false, .follow_symbolic_links = false};
	node_t root = {.displayed_name = NULL, .path = NULL, .displayed_name_text_color = DEFAULT_TEXT_COLOR};
	for (unsigned int argument_number = 1; argument_number < argc; argument_number++) {
		if (strcmp(*(argv + argument_number), SHOW_HIDDEN_FILES_FLAG) == 0) {
			// this test checks for duplicate arguments, e.g command with duplicates : my-tree -a -a -a
			if (command_flags.show_hidden_files) {
				fprintf(stderr, "invalid argument: %s flag has been used more than once\n", SHOW_HIDDEN_FILES_FLAG);
				exit(EXIT_FAILURE);
			}
			command_flags.show_hidden_files = true;
		} else if (strcmp(*(argv + argument_number), FOLLOW_SYMBOLIC_LINKS_FLAG) == 0) {
			if (command_flags.follow_symbolic_links) {
				fprintf(stderr, "invalid argument: %s flag has been used more than once\n", FOLLOW_SYMBOLIC_LINKS_FLAG);
				exit(EXIT_FAILURE);
			}
			command_flags.follow_symbolic_links = true;
		} else if (root.path == NULL) {
			root.path = *(argv + argument_number);	
		} else {
			fprintf(stderr, "invalid argument: %s\n", *(argv + argument_number));
			exit(EXIT_FAILURE);
		}
	}
	char filename[500] = {0};
	if (root.path) {
		int (*stat_function_pointer) (const char * restrict, struct stat * restrict);
		stat_function_pointer = command_flags.follow_symbolic_links ? stat : lstat;
		struct stat stat_buff;
		if (stat_function_pointer(root.path, &stat_buff) == -1) {
			perror("failed to verify the path argument");
			exit(EXIT_FAILURE);
		} else if (!S_ISDIR(stat_buff.st_mode)) {
			fprintf(stderr, "invalid argument: %s path is not a directory\n", root.path);
			exit(EXIT_FAILURE);
		}
		unsigned int root_path_length = strlen(root.path) + 1;
		char root_path_copy[root_path_length];
		root_path_copy[root_path_length - 1] = '\0';
		strcpy(root_path_copy, root.path);
		// a copy of root.displayed_name is required because basename may modify the contents of its path parameter
		char *basename_tmp = basename(root_path_copy);
		root.displayed_name = strncpy(filename, basename_tmp, sizeof(filename) - 1);
	} else {
		root.displayed_name = ".";
		root.path = ".";
	}
	create_directory_tree(&root, &command_flags, false, 0);
	draw_directory_tree(&root);
}

void create_directory_tree(node_t *node, command_flags_t *command_flags, bool skip_open_dir, unsigned int level) {
	if (directory_tree_depth < level) {
		directory_tree_depth = level;
	}
	if (skip_open_dir) {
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
			(!command_flags->show_hidden_files && *directory_entry_pointer->d_name == '.')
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
			skip_open_dir = command_flags->follow_symbolic_links ? 
				directory_entry_pointer->d_type != DT_DIR && directory_entry_pointer->d_type != DT_LNK :
				directory_entry_pointer->d_type != DT_DIR;
		#else
			skip_open_dir = false;
			if (!command_flags->follow_symbolic_links) {
				struct stat stat_buff;
				if (lstat(node_child_pointer->path, &stat_buff) == 0) {
					skip_open_dir = !S_ISDIR(stat_buff.st_mode);
				} else {
					node_child_pointer->displayed_name_text_color = ERROR_TEXT_COLOR;
					skip_open_dir = true;	
					char *error_cause_message = strerror(errno);
					fprintf(stderr, "failed to obtain information about the file %s: %s", node->path, error_cause_message);
				}
			}
		#endif
		create_directory_tree(node_child_pointer, command_flags, skip_open_dir, level + 1);
	}
	closedir(directory_pointer);
}

void draw_directory_tree_without_visual_formatting(node_t *node) {
	puts(node->path);
	for (unsigned int child_number = 0; child_number < node->children_count; child_number++) {
		draw_directory_tree_without_visual_formatting(node->children[child_number]);
	}
}

void draw_directory_tree(node_t *root) {
	printf(ANSI_ESCAPE_SEQUENCE_FORMAT "%s" ANSI_ESCAPE_SEQUENCE_FORMAT "\n", (int) root->displayed_name_text_color, root->displayed_name, (int) DEFAULT_TEXT_COLOR);

	for (unsigned int root_child_number = 0; root_child_number < root->children_count; root_child_number++) {
		/*
		 * buff_length can be -1 if the directory tree depth is 0, similarly, when the directory tree depth
		 * is 1 buff_length will be 0, however, for the first case, this loop is not entered and in the
		 * second case the buff is not accessed also because the loop is not entered.
		 */
		size_t buff_length = INDENTATION_SIZE * (directory_tree_depth - 1);
		char* buff = (char*) calloc(buff_length + 1, sizeof(char));
		if (!buff) {
			perror("failed to allocate heap memory for buffer");
			exit(EXIT_FAILURE);
		}
		draw_directory_tree_node(*(root->children + root_child_number), buff, 0, root_child_number);
	}
} 

void draw_directory_tree_node(node_t *node, char *buff, unsigned int level, unsigned int node_number) {
	char indented_marker[INDENTATION_SIZE + 1] = {0};
	memset(indented_marker, '_', INDENTATION_SIZE);
	*indented_marker = '|';
	printf("%s%s", buff, indented_marker);
	printf(ANSI_ESCAPE_SEQUENCE_FORMAT "%s" ANSI_ESCAPE_SEQUENCE_FORMAT "\n", (int) node->displayed_name_text_color, node->displayed_name, (int) DEFAULT_TEXT_COLOR);
	for (unsigned int child_number = 0; child_number < node->children_count; child_number++) {
		char *indented_buff = buff + level * INDENTATION_SIZE;
		memset(indented_buff, ' ', INDENTATION_SIZE);
		if (node_number < node->parent->children_count - 1) {
			*indented_buff = '|';
		}
		draw_directory_tree_node(node->children[child_number], buff, level + 1, child_number);
		memset(indented_buff, '\0', INDENTATION_SIZE);
	}
}

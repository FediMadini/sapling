#define _DEFAULT_SOURCE

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_DIRECTORY_ENTRIES 5 

#define INDENTATION_SIZE 4 

typedef struct node_t {
	char *name;
	char *path;
	struct node_t *children[MAX_DIRECTORY_ENTRIES];
	struct node_t *parent;
	unsigned int children_count;
} node_t;

void create_directory_tree(node_t *parent, unsigned char skip_open_dir, unsigned int level);
void draw_directory_tree_without_visual_formatting(node_t *node); 
void draw_directory_tree(node_t *node); 
void draw_directory_tree_node(node_t *node, char *buff, unsigned int level, unsigned int node_number);

unsigned int directory_tree_depth = 0;

int main() {
	node_t root = {.name = ".", .path = "."};
	create_directory_tree(&root, 0, 0);
	draw_directory_tree(&root);
}

void create_directory_tree(node_t *node, unsigned char skip_open_dir, unsigned int level) {
	if (directory_tree_depth < level) {
		directory_tree_depth = level;
	}
	if (skip_open_dir) {
		return;
	}
	DIR *directory_pointer = opendir(node->path);
	if (!directory_pointer) {
		if (errno != ENOTDIR) {
			char error_message[strlen(node->path) + 100];
			snprintf(error_message, sizeof(error_message), "failed to open the directory %s", node->path);
			perror(error_message);
		}
		return;
	}
	while (1) {
		if (node->children_count >= MAX_DIRECTORY_ENTRIES) {
			fprintf(stderr, "failed to read the full contents of the directory %s: reached max directory entries count\n", node->path);
			break;
		}
		errno = 0;
		struct dirent *directory_entry_pointer = readdir(directory_pointer);
		if (!directory_entry_pointer) {
			// end of the directory stream was not reached 
			if (errno != 0) {
				char error_message[strlen(node->path) + 100];
				snprintf(error_message, sizeof(error_message), "failed to read the full contents of the directory %s", node->path);
				perror(error_message);
			}
			break;
		}
		if (
			!directory_entry_pointer->d_ino ||
			!strcmp(directory_entry_pointer->d_name, ".") ||
			!strcmp(directory_entry_pointer->d_name, "..")
		) {
			continue;
		}
		node_t *node_child_pointer = (node_t*) malloc(sizeof(node_t));
		size_t node_child_name_length = strlen(directory_entry_pointer->d_name) ;
		char* node_child_name = (char*) calloc(node_child_name_length + 1, sizeof(char));
		size_t node_child_path_length = strlen(node->path) + node_child_name_length + 1;
		char* node_child_path = (char*) calloc(node_child_path_length + 1, sizeof(char));
		if (!node_child_pointer || !node_child_name || !node_child_path) {
			perror("unable to allocate heap memory for a new node");
			exit(EXIT_FAILURE);
		}

		strcpy(node_child_name, directory_entry_pointer->d_name);
		strcpy(node_child_path, node->path);
		strcat(node_child_path, "/"); /* linux path seperator */
		strcat(node_child_path, node_child_name);
		
		node_child_pointer->name = node_child_name;
		node_child_pointer->path = node_child_path;
		
		node_child_pointer->children_count = 0;
		node_child_pointer->parent = node;
		node->children[(node->children_count)++] = node_child_pointer;
		
		#if defined(_DIRENT_HAVE_D_TYPE) && defined(DT_DIR)
			if (directory_entry_pointer->d_type == DT_DIR) {
				create_directory_tree(node_child_pointer, 0, level + 1);
			} else {
				create_directory_tree(node_child_pointer, 1, level + 1);
			}
		#else
			create_directory_tree(node_child_pointer, 0, level + 1);
		#endif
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
	puts(".");
	for (unsigned int root_child_number = 0; root_child_number < root->children_count; root_child_number++) {
		/*
		 * buff_length can be -1 if the directory tree depth is 0, similarly, when the directory tree depth
		 * is 1 buff_length will be 0, however, for the first case, this loop is not entered and in the
		 * second case the buff is not accessed also because the loop is not entered.
		 */
		size_t buff_length = INDENTATION_SIZE * (directory_tree_depth - 1);
		char* buff = (char*) calloc(buff_length + 1, sizeof(char));
		if (!buff) {
			perror("unable to allocate heap memory for buffer");
			exit(EXIT_FAILURE);
		}
		draw_directory_tree_node(*(root->children + root_child_number), buff, 0, root_child_number);
	}
} 

void draw_directory_tree_node(node_t *node, char *buff, unsigned int level, unsigned int node_number) {
	char indented_marker[INDENTATION_SIZE + 1] = {0};
	memset(indented_marker, '_', INDENTATION_SIZE);
	*indented_marker = '|';
	printf("%s%s%s\n", buff, indented_marker, node->name);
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

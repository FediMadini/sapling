#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define MAX_NAME_LENGTH 100
#define MAX_DIRECTORY_ENTRIES 1000
#define MAX_PATH_LENGTH 1000

#define INDENTATION_SIZE 2

typedef struct node_t {
	char name[MAX_NAME_LENGTH];
	char path[MAX_PATH_LENGTH];
	struct node_t *children[MAX_DIRECTORY_ENTRIES];
	struct node_t *parent;
	unsigned int children_count;
} node_t;

void create_tree(node_t *parent);
void draw_tree_without_visual_formatting(node_t *node); 
void draw_tree(node_t *node); 
void draw_node(node_t *node, char *buff, unsigned int lvl, unsigned int node_number);

int main() {
	node_t root = {.name = ".", .path = "."};
	create_tree(&root);
	draw_tree(&root);
}

void create_tree(node_t *parent) {
	DIR *directory_pointer = opendir(parent->path);
	if (!directory_pointer) {
		// TODO specify the name of the directory that couldn't be opened
		perror("failed to open the directory");
		return;
	}
	struct dirent *directory_entry_pointer;
	while (directory_entry_pointer = readdir(directory_pointer)) {
		if (
			!directory_entry_pointer->d_ino ||
			!strcmp(directory_entry_pointer->d_name, ".") ||
			!strcmp(directory_entry_pointer->d_name, "..")
		) {
			continue;
		}

		// create a new child node
		node_t *node_pointer = (node_t*) malloc(sizeof(node_t));
		if (!node_pointer) {
			perror("unable to allocate memory for a new node");
			continue;
		}
		node_pointer->parent = parent;
		strcpy(node_pointer->name, directory_entry_pointer->d_name);
		strcpy(node_pointer->path, parent->path);
		strcat(node_pointer->path, "/");
		strcat(node_pointer->path, node_pointer->name);

		// add the child to the parent's children
		(parent->children)[(parent->children_count)++] = node_pointer;

		struct stat stat_buffer;
		if (
			!stat(node_pointer->path, &stat_buffer) &&
			S_ISDIR(stat_buffer.st_mode)
		) {
			create_tree(node_pointer);
		}
	}
	closedir(directory_pointer);
}

void draw_tree_without_visual_formatting(node_t *node) {
	puts(node->path);
	for (unsigned int child_number = 0; child_number < node->children_count; child_number++) {
		draw_tree(node->children[child_number]);
	}
}

void draw_tree(node_t *root) {
	puts(".");
	for (unsigned int root_child_number = 0; root_child_number < root->children_count; root_child_number++) {
		// move buff to heap instead of stack
		char buff[5000];
		memset(buff, '\0', sizeof(buff));
		draw_node(*(root->children + root_child_number), buff, 0, root_child_number);
	}
} 

void draw_node(node_t *node, char *buff, unsigned int lvl, unsigned int node_number) {
	printf("%s%s%s\n", buff, "|_", node->name);
	for (unsigned int child_number = 0; child_number < node->children_count; child_number++) {
		char *indented_buff = buff + lvl * INDENTATION_SIZE;
		// verify buffer overflow scenario
		memset(indented_buff, ' ', INDENTATION_SIZE);
		if (node_number < node->parent->children_count - 1) {
			*indented_buff = '|';
		}
		draw_node(node->children[child_number], buff, lvl + 1, child_number);
		memset(indented_buff, '\0', INDENTATION_SIZE);
	}
}

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define MAX_NAME_LENGTH 100
#define MAX_DIRECTORY_ENTRIES 1000
#define MAX_PATH_LENGTH 1000

typedef struct node_t {
	char name[MAX_NAME_LENGTH];
	char path[MAX_PATH_LENGTH];
	struct node_t *children[MAX_DIRECTORY_ENTRIES];
	struct node_t *parent;
	int children_count;
} node_t;

void create_tree(node_t *parent);
void draw_tree(node_t *node);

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

void draw_tree(node_t *node) {
	printf("%s\n", node->name);
	for (int i = 0; i < node->children_count; i++) {
		draw_tree((node->children)[i]);
	}
}

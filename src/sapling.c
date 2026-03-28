#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include "file_path_buffer.h"
#include "sapling_test_wrappers.h"

#define FOLLOW_SYMBOLIC_LINKS_FLAG "-l"
#define SHOW_HIDDEN_FILES_FLAG "-a"

#define ANSI_ESCAPE_SEQUENCE_FORMAT "\x1b[%dm"

#define INDENTATION_SIZE 3
#define DISPLAYED_TREE_MAX_DEPTH 500

#define ERROR_MESSAGE_BUFF_SIZE 1000

typedef enum {
	ERROR_TEXT_COLOR = 31,
	DIRECTORY_TEXT_COLOR = 32,
	SYMBOLIC_LINK_TEXT_COLOR = 36,
	FILE_TEXT_COLOR = 33,
	DEFAULT_TEXT_COLOR = 39
} AnsiColorCode;

typedef struct {
	bool show_hidden_files;
	bool follow_symbolic_links;
	bool has_file_path;
} CommandFlags;

static void draw_directory_tree(
	FilePathBuffer *file_path_buff,
	AnsiColorCode displayed_file_name_text_color,
	bool is_last_directory_entry,
	unsigned int level);

void draw_directory_tree_without_visual_effect(FilePathBuffer *file_path_buffer);

static CommandFlags COMMAND_FLAGS;
static unsigned int DIRECTORY_TREE_DIRECTORY_COUNT, DIRECTORY_TREE_FILE_COUNT;

int main(int argc, char **argv) {

	FilePathBuffer file_path_buff;

	for (unsigned int argument_number = 1; argument_number < argc; argument_number++) {
		if (strcmp(*(argv + argument_number), SHOW_HIDDEN_FILES_FLAG) == 0) {
			// this test checks for duplicate arguments,
			// e.g command with duplicates : my-tree -a -a -a
			if (COMMAND_FLAGS.show_hidden_files) {
				fprintf(
					stderr,
					"invalid argument: %s flag has been used more than once\n",
					SHOW_HIDDEN_FILES_FLAG);
				exit(EXIT_FAILURE);
			}

			COMMAND_FLAGS.show_hidden_files = true;
		} else if (strcmp(*(argv + argument_number), FOLLOW_SYMBOLIC_LINKS_FLAG) == 0) {
			if (COMMAND_FLAGS.follow_symbolic_links) {
				fprintf(
					stderr,
					"invalid argument: %s flag has been used more than once\n",
					FOLLOW_SYMBOLIC_LINKS_FLAG);
				exit(EXIT_FAILURE);
			}

			COMMAND_FLAGS.follow_symbolic_links = true;
		} else {
			if (COMMAND_FLAGS.has_file_path)
			{
				fprintf(stderr, "invalid argument: file path has already been specified");
				exit(EXIT_FAILURE);
			}

			if (file_path_buffer_init(&file_path_buff, 4 * 1024, *(argv + argument_number)) != 0)
			{
				fprintf(stderr, "failed to created an initialize the file path buffer\n");
				exit(EXIT_FAILURE);
			}

			COMMAND_FLAGS.has_file_path = true;
		} 
	}

	if (!COMMAND_FLAGS.has_file_path) {
		if (file_path_buffer_init(&file_path_buff, 4 * 1024, ".") != 0)
		{
			fprintf(stderr, "failed to created an initialize the file path buffer\n");
			exit(EXIT_FAILURE);
		}
	}

	draw_directory_tree(&file_path_buff, DEFAULT_TEXT_COLOR, false, 0);
	printf("\n%u directories, %u files\n", DIRECTORY_TREE_DIRECTORY_COUNT, DIRECTORY_TREE_FILE_COUNT);
}

static void draw_directory_tree(
		FilePathBuffer *file_path_buff,
		AnsiColorCode displayed_file_name_text_color,
		bool is_last_directory_entry,
		unsigned int level) {

	static char indentation_buff[INDENTATION_SIZE * (DISPLAYED_TREE_MAX_DEPTH - 1) + 1] = {0};
	static char indentation_marker[INDENTATION_SIZE + 1] = {0};
	
	char error_message_buff[ERROR_MESSAGE_BUFF_SIZE] = {0};

	if (displayed_file_name_text_color == DEFAULT_TEXT_COLOR) {
		struct stat stat_buff;
		if (wrap_lstat(file_path_buffer_file_path(file_path_buff), &stat_buff) == 0) {
			if (S_ISDIR(stat_buff.st_mode)) {
				displayed_file_name_text_color = DIRECTORY_TEXT_COLOR;	
			} else if (S_ISLNK(stat_buff.st_mode)) {
				displayed_file_name_text_color = SYMBOLIC_LINK_TEXT_COLOR;	
			} else {
				displayed_file_name_text_color = FILE_TEXT_COLOR;	
			}	
		} else {
			displayed_file_name_text_color = ERROR_TEXT_COLOR;
			size_t number_of_bytes_written = snprintf(
				error_message_buff,
				sizeof(error_message_buff),
				" failed to obtain information about the file: %s",
				strerror(errno));
			assert(number_of_bytes_written < sizeof(error_message_buff));
		}
	}

	char symbolic_link_target_path_buff[4 * 1024] = {0};

	if (displayed_file_name_text_color == SYMBOLIC_LINK_TEXT_COLOR) {
		size_t symbolic_link_target_path_buff_size = sizeof(symbolic_link_target_path_buff);
		char *symbolic_link_target_path_buff_pointer = symbolic_link_target_path_buff;

		size_t number_of_bytes_written = snprintf(
				symbolic_link_target_path_buff_pointer,
				symbolic_link_target_path_buff_size, " -> ");
		
		symbolic_link_target_path_buff_pointer += number_of_bytes_written; 
		symbolic_link_target_path_buff_size -= number_of_bytes_written;
		// readlink will not cause a buffer overflow
		number_of_bytes_written = readlink(
				file_path_buffer_file_path(file_path_buff),
				symbolic_link_target_path_buff_pointer,
				symbolic_link_target_path_buff_size);

		if (number_of_bytes_written != -1) {
			// check if truncation occured
			assert(number_of_bytes_written < symbolic_link_target_path_buff_size);
			// readlink does not append a terminating null byte
			symbolic_link_target_path_buff_pointer[number_of_bytes_written] = '\0';
		}
	}

	bool skip_open_directory = COMMAND_FLAGS.follow_symbolic_links ? 
		displayed_file_name_text_color != DIRECTORY_TEXT_COLOR &&
		displayed_file_name_text_color != SYMBOLIC_LINK_TEXT_COLOR : 
		displayed_file_name_text_color != DIRECTORY_TEXT_COLOR;
	
	displayed_file_name_text_color == DIRECTORY_TEXT_COLOR ?
		DIRECTORY_TREE_DIRECTORY_COUNT++ : DIRECTORY_TREE_FILE_COUNT++;

	DIR *open_directory_pointer = NULL;

	if (!skip_open_directory) {
		open_directory_pointer = wrap_opendir(file_path_buffer_file_path(file_path_buff));
		if (open_directory_pointer == NULL && errno != ENOTDIR) {
			displayed_file_name_text_color = ERROR_TEXT_COLOR;
			size_t number_of_bytes_written = snprintf(
					error_message_buff,
					sizeof(error_message_buff),
					" failed to open the directory: %s",
					strerror(errno));
			assert(number_of_bytes_written < sizeof(error_message_buff));
		}
	}

	printf(
		"\n%s%s" ANSI_ESCAPE_SEQUENCE_FORMAT "%s" ANSI_ESCAPE_SEQUENCE_FORMAT "%s%s",
		indentation_buff,
		indentation_marker,
		(int) displayed_file_name_text_color,
		file_path_buffer_file_name(file_path_buff),
		(int) DEFAULT_TEXT_COLOR,
		symbolic_link_target_path_buff,
		error_message_buff);

	/* there is no indentation marker for the directory tree root, fill it after the root is printed */
	if (level == 0) {
		memset(indentation_marker, '_', INDENTATION_SIZE);
		*indentation_marker = '|';
	}

	if (open_directory_pointer == NULL) {
		file_path_buffer_pop(file_path_buff);
		return;
	}

	char *local_indentation_buff = NULL;
	char previous_directory_entry_file_name_buff[256] = {0};
	AnsiColorCode previous_directory_entry_color_code = DEFAULT_TEXT_COLOR;

	char *current_directory_file_path = NULL;

	#ifdef TEST
		current_directory_file_path = strdup(file_path_buffer_file_path(file_path_buff));
	#endif

	while (true) {
		errno = 0;
		struct dirent *directory_entry_pointer = wrap_readdir(
				open_directory_pointer,
				current_directory_file_path);
		// we need a copy of the value set to errno by wrap_readdir since errno is a global variabe
		// and it can be modified by other functions
		unsigned int local_errno = errno;
		if (directory_entry_pointer == NULL) {
			if (*previous_directory_entry_file_name_buff != '\0') {
				draw_directory_tree(
						file_path_buff,
						previous_directory_entry_color_code,
						local_errno == 0,
						level + 1);
			}	
			// error and not eof	
			if (local_errno != 0) {
				size_t number_of_bytes_written = snprintf(
						error_message_buff,
						sizeof(error_message_buff),
						"... failed to read the rest of the contents of the directory %s: %s",
						file_path_buffer_file_path(file_path_buff),
						strerror(local_errno));
				assert(number_of_bytes_written < sizeof(error_message_buff));

				file_path_buffer_append(file_path_buff, error_message_buff);
				draw_directory_tree(file_path_buff, ERROR_TEXT_COLOR, true, level + 1);
			}
			/* clear the indentation filled for the next level */
			if (local_indentation_buff != NULL) {
				*local_indentation_buff = '\0';
			}
			break;
		}

		if (
			directory_entry_pointer->d_ino == 0 ||
			strcmp(directory_entry_pointer->d_name, ".") == 0 ||
			strcmp(directory_entry_pointer->d_name, "..") == 0 ||
			(*directory_entry_pointer->d_name == '.' && !COMMAND_FLAGS.show_hidden_files)) {
				continue;
		}

		if (*previous_directory_entry_file_name_buff != '\0') {
			draw_directory_tree(
					file_path_buff,
					previous_directory_entry_color_code,
					false,
					level + 1);
		} else if (level > 0) {
			// we can switch to a dynamic array instead
			if (level == DISPLAYED_TREE_MAX_DEPTH) {
				fprintf(stderr, "reached maximum depth");
				exit(EXIT_FAILURE);
			}
			/* fill the next level indentation buffer once, when there is an entry in the directory */
			size_t indentation_offset = INDENTATION_SIZE * (level - 1);
			local_indentation_buff = indentation_buff + indentation_offset;
			memset(local_indentation_buff, ' ', INDENTATION_SIZE);
			if (!is_last_directory_entry) {
				*local_indentation_buff = '|';
			}
		}

		size_t number_of_bytes_written = snprintf(
				previous_directory_entry_file_name_buff,
				sizeof(previous_directory_entry_file_name_buff),
				"%s",
				directory_entry_pointer->d_name);
		assert(number_of_bytes_written < sizeof(previous_directory_entry_file_name_buff));

		if (file_path_buffer_append(file_path_buff, previous_directory_entry_file_name_buff) != 0)
		{
			fprintf(stderr, "failed to append to the file path buffer");	
			exit(EXIT_FAILURE);
		}

		#if defined(_DIRENT_HAVE_D_TYPE) && defined(DT_DIR) && defined(DT_LNK)
			if (directory_entry_pointer->d_type == DT_DIR) {
				previous_directory_entry_color_code = DIRECTORY_TEXT_COLOR;
			} else if (directory_entry_pointer->d_type == DT_LNK) {
				previous_directory_entry_color_code = SYMBOLIC_LINK_TEXT_COLOR;
			} else {
				previous_directory_entry_color_code = FILE_TEXT_COLOR;
			}		
		#endif
	}

	file_path_buffer_pop(file_path_buff);
	closedir(open_directory_pointer);
}

void draw_directory_tree_without_visual_effect(FilePathBuffer *file_path_buffer)
{
	printf(
		"file_path: %s | file_name: %s\n",
		file_path_buffer_file_path(file_path_buffer),
		file_path_buffer_file_name(file_path_buffer));

	DIR *open_directory_pointer = opendir(file_path_buffer_file_path(file_path_buffer));

	if (open_directory_pointer == NULL)
	{
		file_path_buffer_pop(file_path_buffer);	
		return;
	}

	struct dirent *directory_entry_pointer = NULL;
	while ((directory_entry_pointer = readdir(open_directory_pointer)) != NULL)
	{
		if (
			directory_entry_pointer->d_ino == 0 ||
			strcmp(directory_entry_pointer->d_name, ".") == 0 ||
			strcmp(directory_entry_pointer->d_name, "..") == 0) {
				continue;
		}

		file_path_buffer_append(file_path_buffer, directory_entry_pointer->d_name);

		draw_directory_tree_without_visual_effect(file_path_buffer);
	}

	file_path_buffer_pop(file_path_buffer);	
	closedir(open_directory_pointer);
}






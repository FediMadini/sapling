#include <sys/types.h>

typedef struct {
	char  *base;
	ssize_t last_path_seperator_offset;
	size_t capacity;
	size_t size;
} FilePathBuffer;

int file_path_buffer_init(FilePathBuffer *file_path_buff, size_t initial_buff_size, const char *path);

int file_path_buffer_append(FilePathBuffer *file_path_buff, const char *component);

void file_path_buffer_pop(FilePathBuffer *file_path_buff);

char *file_path_buffer_file_path(FilePathBuffer *file_path_buff);

char *file_path_buffer_file_name(FilePathBuffer *file_path_buff);


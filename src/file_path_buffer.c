#include "file_path_buffer.h"

#include <assert.h>
#include <libgen.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int file_path_buffer_grow(FilePathBuffer *file_path_buffer);

int file_path_buffer_init(FilePathBuffer *file_path_buffer, size_t initial_buff_size, const char *path)
{
	size_t path_length = strlen(path);
	
	if (path_length + 1 > initial_buff_size)
	{
		initial_buff_size *= 2;
	}

	char *result = (char *) calloc(initial_buff_size, sizeof(char));

	if (result == NULL)
	{
		return 1;
	}

	strcpy(result, path);

	*file_path_buffer = (FilePathBuffer) {
		.base = result,
	       	.last_path_seperator_offset = -1, // we need another solution, maybe we can store the address of last /
		.capacity = initial_buff_size - path_length,
		.size = initial_buff_size
	};

	assert(*(file_path_buffer->base + file_path_buffer->size - file_path_buffer->capacity) == '\0');

	return 0;
}

int file_path_buffer_append(FilePathBuffer *file_path_buffer, const char *component)
{
	size_t component_length = strlen(component);

	if (component_length + 2 > file_path_buffer->capacity && file_path_buffer_grow(file_path_buffer) != 0)
	{	
		return 1;
	}

	size_t offset = file_path_buffer->size - file_path_buffer->capacity;

	sprintf(
		file_path_buffer->base + offset,
		"/%s",
		component);

	file_path_buffer->capacity -= component_length + 1;
	file_path_buffer->last_path_seperator_offset = offset;

	assert(*(file_path_buffer->base + file_path_buffer->size - file_path_buffer->capacity) == '\0');
	assert(*(file_path_buffer->base + file_path_buffer->last_path_seperator_offset));

	return 0;
}

static int file_path_buffer_grow(FilePathBuffer *file_path_buffer)
{
	char *result = (char *) realloc(file_path_buffer->base, file_path_buffer->size * 2);
	if (result == NULL)
	{
		return 1;
	}

	file_path_buffer->base = result;
	file_path_buffer->capacity = file_path_buffer->size;
	file_path_buffer->size *= 2;

	return 0;
}

char *file_path_buffer_file_name(FilePathBuffer *file_path_buffer)
{
	if (file_path_buffer->last_path_seperator_offset == -1)
	{
		char file_path_copy_buff[4 * 1024] = {0};
		unsigned int number_of_bytes_written = snprintf(
				file_path_copy_buff,
				sizeof(file_path_copy_buff), 
				"%s", file_path_buffer->base);
		
		assert(number_of_bytes_written < sizeof(file_path_copy_buff));	

		// instead of relying on basename we can create our own version to avoid
		// creating a copy
		return basename(file_path_copy_buff);
	}

	return file_path_buffer->base + file_path_buffer->last_path_seperator_offset + 1;
}

char *file_path_buffer_file_path(FilePathBuffer *file_path_buff)
{
	return file_path_buff->base;
}

// we can change the return type to int where each return value > 0 represents an error code
// we can also use macros with meaningful names to indicate the error
void file_path_buffer_pop(FilePathBuffer *file_path_buffer)
{
	if (file_path_buffer->last_path_seperator_offset == -1)
	{
		return;
	}
	// update capacity
	file_path_buffer->capacity += strlen(file_path_buffer->base + file_path_buffer->last_path_seperator_offset);

	*(file_path_buffer->base + file_path_buffer->last_path_seperator_offset) = '\0';	

	ssize_t updated_last_path_seperator_offset = file_path_buffer->last_path_seperator_offset - 1;
	for (;
		updated_last_path_seperator_offset >= 0 &&
		*(file_path_buffer->base + updated_last_path_seperator_offset) != '/';
		updated_last_path_seperator_offset--)
	;

	file_path_buffer->last_path_seperator_offset = *(file_path_buffer->base + updated_last_path_seperator_offset) == '/' ?
		updated_last_path_seperator_offset : -1;
}

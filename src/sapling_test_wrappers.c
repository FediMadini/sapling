#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <libgen.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

int wrap_lstat(char *file_path, struct stat *stat_buff)
{
    #ifndef TEST
    return lstat(file_path, stat_buff);
    #else
    char *files_with_lstat_errors = getenv("files_with_lstat_errors");
    if (files_with_lstat_errors == NULL)
    {
        // directory with 0777 permissions
        *stat_buff = (struct stat) {.st_mode = 16877};
        return 0;
    }

    char *token = strtok(files_with_lstat_errors, ":");
    while (token != NULL)
    {
        if (strcmp(token, file_path) == 0)
        {
            errno = ENAMETOOLONG;
            return 1;
        }
        token = strtok(NULL, ":");
    }

    return lstat(file_path, stat_buff);
    #endif
}

DIR *wrap_opendir(char *file_path)
{
    #ifndef TEST
    return opendir(file_path);
    #else
    char *files_with_opendir_errors = getenv("files_with_opendir_errors");
    if (files_with_opendir_errors == NULL)
    {
	    return opendir(file_path);
    }

    char *token = strtok(files_with_opendir_errors, ":");
    while (token != NULL)
    {
        if (strcmp(token, file_path) == 0)
        {
            errno = EMFILE;
            return NULL;
        }
        token = strtok(NULL, ":");
    }
    return opendir(file_path);
    #endif
}

struct dirent *wrap_readdir(DIR *directory_pointer, char *parent_directory_path)
{
    #ifndef TEST
    return readdir(directory_pointer);
    #else
    char *files_with_readdir_errors_env_variable = getenv("files_with_readdir_errors");
    if (files_with_readdir_errors_env_variable == NULL)
    {
        return readdir(directory_pointer);
    }

    char *files_with_readdir_errors = strdup(files_with_readdir_errors_env_variable);

    char *all_files_env_variable = getenv("all_files");
    assert(all_files_env_variable != NULL);

    char *all_files = strdup(all_files_env_variable);

    static char *displayed_file_names[1000] = {0};
    static size_t displayed_file_names_count = 0;

    char *file_path = strtok(all_files, ":");
    char *child_file_path = NULL;

    while (file_path != NULL)
    {
	char *file_path_copy = strdup(file_path);
        if (strcmp(parent_directory_path, dirname(file_path_copy)) != 0)
        {
            file_path = strtok(NULL, ":");
            continue;
        }

	free(file_path_copy);

        size_t i = 0;
        for (
            ;i < displayed_file_names_count &&
            (strcmp(displayed_file_names[i], file_path) != 0);
            i++)
            ;
        if (i == displayed_file_names_count)
        {
		assert(displayed_file_names_count + 1 < sizeof(displayed_file_names));
                child_file_path = strdup(file_path);
                displayed_file_names[displayed_file_names_count++] = child_file_path; 
                break;
        }

	file_path = strtok(NULL, ":");
    }

    if (child_file_path == NULL)
    {
        // parent has no children
        return NULL;
    }

    char *file_with_error_path = strtok(files_with_readdir_errors, ":");
    while (file_with_error_path != NULL)
    {
        if (strcmp(file_with_error_path, child_file_path) == 0)
        {
            errno = EBADF;
            return NULL;
        }
        file_with_error_path = strtok(NULL, ":");
    }

    struct dirent *child_directory_entry_pointer = (struct dirent *) malloc(sizeof(struct dirent));
    assert(child_directory_entry_pointer != NULL);

    *child_directory_entry_pointer = (struct dirent) {0};
    child_directory_entry_pointer->d_ino = 1;

    char *child_file_path_copy = strdup(child_file_path);

    snprintf(
	child_directory_entry_pointer->d_name,
	sizeof(child_directory_entry_pointer->d_name),
	"%s", basename(child_file_path_copy));

    free(child_file_path_copy); 

    return child_directory_entry_pointer;
    #endif
}

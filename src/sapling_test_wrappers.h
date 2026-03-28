#include <dirent.h>
#include <sys/stat.h>

int wrap_lstat(char *file_path, struct stat *stat_buff);

DIR *wrap_opendir(char *file_path);

struct dirent *wrap_readdir(
		DIR *directory_pointer,
		char *parent_directory_path);

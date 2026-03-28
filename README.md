## Description
___

sapling is a command-line tool that displays a directory tree with visual formatting.
Visual formatting includes:
* indentation based on directory depth
* different text colors for each file type: regular file, directory, symbolic link
## Usage
___

```
sapling -a -l directory-path
```
* **-a:** show hidden files (optional)
* **-l:** follow symbolic links when traversing directories (optional)
* **directory-path:** path of the directory to display (defaults to the current working directory)
the parameters can be specified in any order.

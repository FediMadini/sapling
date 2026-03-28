#!/bin/sh

rm -rf bin/

set -e

mkdir bin/

source_code_files_list="sapling file_path_buffer sapling_test_wrappers"

for source_code_file in $source_code_files_list;
do
	gcc -std=c99 -Wall -Werror -g -c src/${source_code_file}.c -o bin/${source_code_file}.o $@
done

object_files_list="sapling.o file_path_buffer.o sapling_test_wrappers.o"

cd bin/
gcc $object_files_list -o sapling

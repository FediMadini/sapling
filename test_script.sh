#!/bin/sh

set -e

./build_script.sh "-g" "-D_POSIX_C_SOURCE=200809L" "-DTEST"

export all_files="0 0/1A 0/1A/2A 0/1A/2A/3A 0/1A/2A/3B 0/1A/2A/3C 0/1A/2B 0/1A/2B/3A 0/1A/2B/3B 0/1A/2B/3C 0/1A/2C 0/1A/2C/3A 0/1A/2C/3B 0/1A/2C/3C 0/1B 0/1B/2A 0/1B/2A/3A 0/1B/2A/3B 0/1B/2A/3C 0/1B/2B 0/1B/2B/3A 0/1B/2B/3B 0/1B/2B/3C 0/1B/2C 0/1B/2C/3A 0/1B/2C/3B 0/1B/2C/3C 0/1C 0/1C/2A 0/1C/2A/3A 0/1C/2A/3B 0/1C/2A/3C 0/1C/2B 0/1C/2B/3A 0/1C/2B/3B 0/1C/2B/3C 0/1C/2C 0/1C/2C/3A 0/1C/2C/3B 0/1C/2C/3C"

for file in $all_files; 
do
	mkdir $file
done

export all_files=0:0/1A:0/1A/2A:0/1A/2A/3A:0/1A/2A/3B:0/1A/2A/3C:0/1A/2B:0/1A/2B/3A:0/1A/2B/3B:0/1A/2B/3C:0/1A/2C:0/1A/2C/3A:0/1A/2C/3B:0/1A/2C/3C:0/1B:0/1B/2A:0/1B/2A/3A:0/1B/2A/3B:0/1B/2A/3C:0/1B/2B:0/1B/2B/3A:0/1B/2B/3B:0/1B/2B/3C:0/1B/2C:0/1B/2C/3A:0/1B/2C/3B:0/1B/2C/3C:0/1C:0/1C/2A:0/1C/2A/3A:0/1C/2A/3B:0/1C/2A/3C:0/1C/2B:0/1C/2B/3A:0/1C/2B/3B:0/1C/2B/3C:0/1C/2C:0/1C/2C/3A:0/1C/2C/3B:0/1C/2C/3C

echo "output with errors"
./bin/sapling 0

echo "********** lstat tests - begin **********"

echo "first test: lstat failed for 0/1A"
export files_with_lstat_errors=0/1A
./bin/sapling 0

echo "second test: lstat failed for 0/1A/2A"
export files_with_lstat_errors=0/1A/2A
./bin/sapling 0

echo "third test: lstat failed for 0/1A/2A/3A"
export files_with_lstat_errors=0/1A/2A/3A
./bin/sapling 0

echo "fourth test: lstat failed for 0/1B"
export files_with_lstat_errors=0/1B
./bin/sapling 0

echo "fifth test: lstat failed for 0/1B/2A"
export files_with_lstat_errors=0/1B/2A
./bin/sapling 0

echo "sixth test: lstat failed for 0/1B/2A/3A"
export files_with_lstat_errors=0/1B/2A/3A
./bin/sapling 0

unset files_with_lstat_errors

echo "********** lstat tests - end **********"

echo "********** opendir tests - begin *********"*

echo "first test: opendir failed for 0/1A"
export files_with_opendir_errors=0/1A
./bin/sapling 0

echo "second test: opendir failed for 0/1A/2A"
export files_with_opendir_errors=0/1A/2A
./bin/sapling 0

echo "third test: opendir failed for 0/1A/2A/3A"
export files_with_opendir_errors=0/1A/2A/3A
./bin/sapling 0

echo "fourth test: opendir failed for 0/1B"
export files_with_opendir_errors=0/1B
./bin/sapling 0

echo "fifth test: opendir failed for 0/1B/2A"
export files_with_opendir_errors=0/1B/2A
./bin/sapling 0

echo "sixth test: opendir failed for 0/1B/2A/3A"
export files_with_opendir_errors=0/1B/2A/3A
./bin/sapling 0

unset files_with_opendir_errors

echo "********** opendir tests - end **********"

echo "********** readdir tests - begin *********"*

echo "first test: readdir failed for 0/1A"
export files_with_readdir_errors=0/1A
./bin/sapling 0

echo "second test: readdir failed for 0/1A/2A"
export files_with_readdir_errors=0/1A/2A
./bin/sapling 0

echo "third test: readdir failed for 0/1A/2A/3A"
export files_with_readdir_errors=0/1A/2A/3A
./bin/sapling 0

echo "fourth test: readdir failed for 0/1B"
export files_with_readdir_errors=0/1B
./bin/sapling 0

echo "fifth test: readdir failed for 0/1B/2A"
export files_with_readdir_errors=0/1B/2A
./bin/sapling 0

echo "sixth test: readdir failed for 0/1B/2A/3A"
export files_with_readdir_errors=0/1B/2A/3A
./bin/sapling 0

echo "seventh test: readdir failed for 0/1A/2B"
export files_with_readdir_errors=0/1A/2B
./bin/sapling 0

##############################################

rm -rf 0

all_files="0 0/1A 0/1A/2A 0/1B"

for file in $all_files; 
do
	mkdir $file
done

echo "eighth test"
export all_files=0:0/1A:0/1A/2A:0/1B
export files_with_readdir_errors=""
./bin/sapling 0

unset files_with_readdir_errors

##############################################

echo "********** readdir tests - end **********"

rm -rf 0

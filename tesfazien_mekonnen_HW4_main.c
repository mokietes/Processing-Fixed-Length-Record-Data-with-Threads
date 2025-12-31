/**************************************************************
* Class::  CSC-415-01 Summer 2025
* Name:: Mekonnen Tesfazien
* Student ID:: 923676946
* GitHub-Name:: mokietes
* Project:: Assignment 4 – Processing FLR Data with Threads
*
* File:: tesfazien_mekonnen_HW4_main.c
*
* Description::
* This program implements a multithreaded C program that reads fixed-length 
* emergency call records from a binary file, extracts datetime and category 
* fields, computes time differences (dispatch delay, travel time, response time), 
* and calculates statistical summaries (mean, median, quartiles, IQR, stddev, etc.) 
* grouped by call type and region (neighborhood or police district).
**************************************************************/
#define _GNU_SOURCE

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

// TODO:
#include <time.h>

#include <unistd.h>
#include <pthread.h>
#include <string.h>
#include <ctype.h>


#define MAX_FIELD_NAME_SIZE     (100)
#define MAX_NAME_SIZE           (100)
#define MAX_RECORD_SIZE         (1024)
#define MAX_THREADS             (10)


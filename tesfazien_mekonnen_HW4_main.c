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

//Data structure for storing header file
typedef struct 
{
    int     width;  //characters field takes up
    char    name[MAX_FIELD_NAME_SIZE]; //field names
} HeaderField;

//Holds all field definishins
typedef struct
{
    int             length; // number of fields
    HeaderField**   fields; // array of field pointers

    int             recordLength; // total size of one record

    int             capacity; //for resizing
} Header;

//To store data and time 
typedef struct {
    time_t  t;  //convert timestamp
    char    buffer[MAX_NAME_SIZE];   //original string  
} DateTime;

//One police call recording with its field
typedef struct {
    char*           callType;
    char            callTypeFinalDesc[MAX_NAME_SIZE];
    char            callTypeOriginalDesc[MAX_NAME_SIZE];
    char            analysisNeighborhood[MAX_NAME_SIZE];
    char            policeDistrict[MAX_NAME_SIZE];
    DateTime        dispatchDatetime;
    DateTime        receivedDatetime;
    DateTime        onsceneDatetime;
    DateTime        enrouteDatetime;
    long timeDt[3];  //Calculate time difference  in sec
} Record;

//Function to print error and exit - For debug
void printErrorAndExit(char* message) {
    fprintf(stderr, "Error: %s\n", message);
    exit(EXIT_FAILURE);
}
//Function to create time/date init
void dateTimeInitialize(DateTime* dt) {
    struct tm tm = {0};

    // Parse the string
    if (strptime(dt->buffer, "%m/%d/%Y %I:%M:%S %p", &tm) == NULL) {
        printErrorAndExit("dateTimeInitialize: strptime failed");
    }

    tm.tm_isdst = -1;
    dt->t = mktime(&tm);
}

Record* recordCreate() {
    Record* record = (Record*) malloc(sizeof(Record));
    return record;
}

//Function to print records
void recordPrint(Record* record) {
    printf("Record\n");
    printf("callType = %s\n", record->callType);
    printf("callTypeFinalDesc = %s\n", record->callTypeFinalDesc);
    printf("callTypeOriginalDesc = %s\n", record->callTypeOriginalDesc);
    printf("analysisNeighborhood = %s\n", record->analysisNeighborhood);
    printf("policeDistrict = %s\n", record->policeDistrict);
    printf("dispatchDatetime = %s -> %ld\n", record->dispatchDatetime.buffer, record->dispatchDatetime.t);
    printf("receivedDatetime = %s -> %ld\n", record->receivedDatetime.buffer, record->receivedDatetime.t);
    printf("onsceneDatetime = %s  -> %ld\n", record->onsceneDatetime.buffer, record->onsceneDatetime.t);
    printf("enrouteDatetime = %s  -> %ld\n", record->enrouteDatetime.buffer, record->enrouteDatetime.t);
    printf("\n");
}

//Group records by calltype
typedef struct {
    const char* callType;
    Record**    records;
    int         length;
    int         capacity;
} CallType;

//The main group to hold multiple call
typedef struct {
    CallType**      callTypes;
    CallType        total;
    int             length;
    int             capacity;
} Group;

//Holding stat results for the data
typedef struct {
    int    count; // how many data points
    double min; // smallest value
    double max; // largest value  
    double median; // middle value when sorted
    double q1; // first quartile (25%)
    double q3; // third quartile (75%)
    double iqr; // interquartile range (q3-q1)
    double lb; // lower bound for outliers
    double ub; // upper bound for outliers
    double mean;   // average
    double stddev;  // standard deviation
} Stats;

//Function I used to compare numbers for sorting
int compare_double(const void* a, const void* b) {

    double da = (*(double*)a);
    double db = (*(double*)b);

    if (da < db) {
        return -1;
    }
    if (da > db) {
        return 1;
    }
    return 0;
}

//Calculate all stat for a group record
Stats calculateStats(CallType* callType, int dtIndex) {
    double* dts = (double*) malloc(sizeof(double) * callType->length);
    for (int i = 0; i < callType->length; i++) {
        dts[i] = callType->records[i]->timeDt[dtIndex];
    }

    int n = callType->length;

    qsort(dts, n, sizeof(double), compare_double); // sort the numbers

    Stats stats;
    stats.count = n;
    stats.min = dts[0];  // first after sorting
    stats.max = dts[n - 1]; // last after sorting

    // Calculate median 
    if (n % 2 == 0)
        stats.median = (dts[n/2 - 1] + dts[n/2]) / 2.0;
    else
        stats.median = dts[n/2];
    
    // Calculate quartiles
    int middle = n / 2;
    if (middle % 2 == 0)
        stats.q1 = (dts[middle / 2 - 1] + dts[middle / 2]) / 2.0;
    else
        stats.q1 = dts[middle / 2]; 

    int upperStart = (n % 2 == 0) ? middle : middle + 1;
    int upperLength = n - upperStart;
    if (upperLength % 2 == 0)
        stats.q3 = (dts[upperStart + upperLength / 2 - 1] + dts[upperStart + upperLength / 2]) / 2.0;
    else
        stats.q3 = dts[upperStart + upperLength / 2];

    stats.iqr = stats.q3 - stats.q1;

    // Calculate outlier bounds
    stats.lb = fmax(stats.min, stats.q1 - 1.5 * stats.iqr);
    stats.ub = fmin(stats.max, stats.q3 + 1.5 * stats.iqr);

    // Calculate average
    double sum = 0.0;
    for (int i = 0; i < n; i++)
        sum += dts[i];
    stats.mean = sum / n;    

    // Calculate standard deviation
    double square_diff = 0.0;
    for (int i = 0; i < n; i++)
        square_diff += (dts[i] - stats.mean) * (dts[i] - stats.mean);
    stats.stddev = sqrt(square_diff / n);

    return stats;
}

//Functon used to call types of records
void callTypePrint(CallType* callType) {
    printf("CallType = %s\n", callType->callType);
    for (int i = 0; i < callType->length; i++) {
        recordPrint(callType->records[i]);
    }
    printf("\n\n");
}

//Function to print group
void groupPrint(Group* group) {
    printf("===GROUP===\n");
    for (int i = 0; i < group->length; i++) {
        callTypePrint(group->callTypes[i]);
    }
    printf("\n");
}

//Function to allocate memory for the record called
void callTypeInsert(CallType* callType, Record *record) {
    if (callType->length >= callType->capacity) {
        int newCapacity = callType->capacity;
        if (newCapacity)
            newCapacity *= 2;
        else
            newCapacity = 1;
        callType->capacity = newCapacity;
        callType->records = (Record**) realloc(callType->records, sizeof(Record*) * newCapacity);
    }
    callType->records[callType->length] = record;
    callType->length += 1;
}

//Function used to group record in which will be insterted into threads
void groupInsert(Group* group, Record* record) {
    // Insert into total
    callTypeInsert(&group->total, record);
    
    // First find if the call type exists in the group
    for (int i = 0; i < group->length; i++) {
        if (strcmp(group->callTypes[i]->callType, record->callType) == 0) {
            callTypeInsert(group->callTypes[i], record);
            return;
        }
    }

    // Create a new Calltype for this
    CallType* callType = (CallType*) malloc(sizeof(CallType));
    callType->callType = record->callType;
    callType->capacity = 0;
    callType->length = 0;
    callType->records = 0;
    callTypeInsert(callType, record);

    // Insert this callType into group
    if (group->length >= group->capacity) {
        int newCapacity = group->capacity;
        if (newCapacity)
            newCapacity *= 2;
        else
            newCapacity = 1;
        
        group->callTypes = (CallType**)realloc(group->callTypes, sizeof(CallType*) * newCapacity);
        group->capacity = newCapacity;
    }

    group->callTypes[group->length] = callType;
    group->length += 1;
}

//Argument passed to each thread 
typedef struct {
    const char*     dataFileName;  // name of data file
    const Header*   header; // field
    int             startIndex; // first record to process
    int             endIndex; // last record to process
    const char*     subField; // field to filter by
    const char*     subFieldValue1; // first region name
    const char*     subFieldValue2; // second region name
} ThreadArg;

Group           total;  //stats for all record
Group           region1; // stat for first area
Group           region2; //stat for second area

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER; //Safery for thread 

//Define functions to use
Header*         headerCreate();
Header*         headerLoad(const char* filename);
void            headerInsertField(Header* header, HeaderField* field);
void            headerFree(Header* header);
HeaderField*    headerFieldCreate();

void            printErrorAndExit(char* message);
char*           readLine(int fileHandle, int* returnLineLength, int* returnEOF);
char*           trimWhiteSpacesInPlace(char *buffer);

//Function for reading field from record buffer
void  readFieldFromRecordBuffer(const char* recordBuffer, const char* fieldName, const Header* header, char* destination) {
    
    // First get the offset of the field from the header
    int found = 0;
    int offset = 0;
    for (int i = 0; i < header->length; i++) {
        if (strcmp(header->fields[i]->name, fieldName) == 0) {
            found = 1;
            break;
        }
        offset += header->fields[i]->width;
    }
    if (!found) {
        printErrorAndExit("Cannot find the required field in the header");
    }

    strcpy(destination, recordBuffer + offset);
}

//Function to get file size
long getFileSize(const char* filename) {
    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        printErrorAndExit("getFileSize - Cannot open the file");
    }
    struct stat st;
    if (fstat(fd, &st) < 0) {
        printErrorAndExit("getFileSize: cannot perform fstat");
    }
    close(fd);
    return st.st_size;
}

//Function used as main for each thread run
void* thread_routine(void* arg) {
    ThreadArg* p = (ThreadArg*) arg;
    
    // Open the data file
    int handle = open(p->dataFileName, O_RDONLY);
    if (handle == -1) {
        printErrorAndExit("cannot open data file");
    }

    char buffer[MAX_RECORD_SIZE];

    //This loop will process each record assigned to its thread
    for (int i = p->startIndex; i <= p->endIndex; i++) {
        // Calculate where this record is in the file
        //This will find the offset 
        off_t offset = (off_t) ((long)i * p->header->recordLength);

        //Read one record from file 
        ssize_t nBytes = pread(handle, buffer, p->header->recordLength, offset);
        if (nBytes != p->header->recordLength) {
            printErrorAndExit("pread did not read whole record");
        }

        // Extract the fields from the record
        Record* record = recordCreate();
        readFieldFromRecordBuffer(buffer, "call_type_final_desc", p->header, record->callTypeFinalDesc);
        readFieldFromRecordBuffer(buffer, "call_type_original_desc", p->header, record->callTypeOriginalDesc);
        readFieldFromRecordBuffer(buffer, "dispatch_datetime", p->header, record->dispatchDatetime.buffer);
        readFieldFromRecordBuffer(buffer, "received_datetime", p->header, record->receivedDatetime.buffer);
        readFieldFromRecordBuffer(buffer, "onscene_datetime", p->header, record->onsceneDatetime.buffer);
        readFieldFromRecordBuffer(buffer, "enroute_datetime", p->header, record->enrouteDatetime.buffer);
        readFieldFromRecordBuffer(buffer, "analysis_neighborhood", p->header, record->analysisNeighborhood);
        readFieldFromRecordBuffer(buffer, "police_district", p->header, record->policeDistrict);
        
        //Find calltypefinaldesc and if not available will pick calltypeoriginalDesc
        if (strlen(record->callTypeFinalDesc)) {
            record->callType = record->callTypeFinalDesc;
        }
        else {
            record->callType = record->callTypeOriginalDesc;
        }

        //If data is missing or not available the record will be skipped
        if (!strlen(record->dispatchDatetime.buffer) 
            || !strlen(record->receivedDatetime.buffer)
            || !strlen(record->onsceneDatetime.buffer)
            || !strlen(record->enrouteDatetime.buffer)
            || !strlen(record->callType)) {

            
            continue;
        }

        // Change data and time into strings to actual time stamp
        dateTimeInitialize(&record->dispatchDatetime);
        dateTimeInitialize(&record->receivedDatetime);
        dateTimeInitialize(&record->onsceneDatetime);
        dateTimeInitialize(&record->enrouteDatetime);

        // Process the time difference that is needed
        record->timeDt[0] = record->dispatchDatetime.t - record->receivedDatetime.t;
        record->timeDt[1] = record->onsceneDatetime.t - record->enrouteDatetime.t;
        record->timeDt[2] = record->onsceneDatetime.t - record->receivedDatetime.t;
        
        // Now push the record to total and its specific region group
        // Use lock because multiple threads are writing same varibale
        pthread_mutex_lock(&lock);

        //Add specific region if it match
        groupInsert(&total, record);
        if (strcmp(p->subField, "analysis_neighborhood") == 0) {
            if (strcmp(p->subFieldValue1, record->analysisNeighborhood) == 0) {
                groupInsert(&region1, record);
            }
            if (strcmp(p->subFieldValue2, record->analysisNeighborhood) == 0) {
                groupInsert(&region2, record);
            }
        }
        else if (strcmp(p->subField, "police_district") == 0) {
            if (strcmp(p->subFieldValue1, record->policeDistrict) == 0) {
                groupInsert(&region1, record);
            }
            if (strcmp(p->subFieldValue2, record->policeDistrict) == 0) {
                groupInsert(&region2, record);
            }
        }

        //remove the lock 
        pthread_mutex_unlock(&lock);
    }

    close(handle);
    return NULL;
}

//Function that will format the final print of the group of record and stat
void calculateStatsAndPrint(const char* tableName1, const char* tableName2, Group* group, int timeDtIndex) {

    printf("%s    -    %s\n\n", tableName1, tableName2);

    printf("%25s |  %s |  %s |  %s  |  %s  |  %s |   %s  |   %s  |   %s  |   %s  |   %s  |   %s \n", 
        "Call Type", "count", "min", "LB", "Q1", "med", "mean", "Q3", "UB", "max", "IQR", "stddev");

    if (group->total.length) {
        Stats total = calculateStats(&group->total, timeDtIndex);
        printf("%25s | %7d| %5d| %5d| %5d| %5d| %8.2f| %6d| %6d| %7d| %7d| %9.2f\n",
            "TOTAL", total.count, (int) total.min, (int) total.lb, (int) total.q1, (int) total.median, total.mean, (int) total.q3, (int) total.ub, (int)total.max, (int) total.iqr, total.stddev);    
    }
    else {
        printf("%25s | %7d| %5d| %5d| %5d| %5d| %8.2f| %6d| %6d| %7d| %7d| %9.2f\n",
            "TOTAL", 0, 0, 0, 0, 0, 0.0, 0, 0, 0, 0, 0.0);    
    }

    for (int i = 0; i < group->length; i++) {
        Stats stats = calculateStats(group->callTypes[i], timeDtIndex);

        printf("%25s | %7d| %5d| %5d| %5d| %5d| %8.2f| %6d| %6d| %7d| %7d| %9.2f\n",
            group->callTypes[i]->callType, stats.count, (int) stats.min, (int) stats.lb, (int) stats.q1, (int) stats.median, stats.mean, (int) stats.q3, (int) stats.ub, (int)stats.max, (int) stats.iqr, stats.stddev);
     
    }

    printf("\n\n");
}


int main (int argc, char *argv[])
{

  //***TO DO***  Look at arguments, initialize application

  //**************************************************************
  // DO NOT CHANGE THIS BLOCK
  //Time stamp start
  struct timespec startTime;
  struct timespec endTime;

  clock_gettime(CLOCK_REALTIME, &startTime);
  //**************************************************************
  
    // Get the line from the command line
  const char* dataFilename = argv[1]; //filename
  const char* filename = argv[2];  // header name
  int numThreads = atoi(argv[3]);  // number of threads
  const char* subField = argv[4];    // field to group by
  const char* subFieldName1 = argv[5];  // first region
  const char* subFieldName2 = argv[6];  //second regin

  
  // Load header to calculate records and findout the file size
  Header* header = headerLoad(filename);
  long dataFileSize = getFileSize(dataFilename);
  int numRecord = dataFileSize / header->recordLength;
  
  //Seting up threads
  pthread_t threads[MAX_THREADS];
  ThreadArg args[MAX_THREADS];
  int recordsPerThread = numRecord / numThreads;

  //create a loop to start the number of threads
  //The treads will divide the process if more than one thread
    for (int i = 0; i < numThreads; i++) {

        int thisRecordLength = recordsPerThread;

        //The last thread will get te left record
        if (i == numThreads - 1) {
            thisRecordLength += numRecord % numThreads;
        }
        
        //calculate which part of the records the thread will process
        int startIndex = i * recordsPerThread;
        int endIndex = startIndex + thisRecordLength - 1;

        //Setting up the arguments for the threads
        args[i].dataFileName = dataFilename;
        args[i].header = header;
        args[i].startIndex = startIndex;
        args[i].endIndex = endIndex;
        args[i].subField = subField;
        args[i].subFieldValue1 = subFieldName1;
        args[i].subFieldValue2 = subFieldName2;

        //Start the thread 
        pthread_create(&threads[i], NULL, thread_routine, &args[i]);

    }
      //After waiting for all threads to finsih this will combine them.
      for (int i = 0; i < numThreads; i++) {
          pthread_join(threads[i], NULL);
      }

      // *** TO DO ***  start your thread processing
      //                wait for the threads to finish


      // ***TO DO *** Display Data
    
      //Display the result
      const char* dtName1 = "Dispatch Time - Received Time";
      const char* dtName2 = "OnScene Time - Enroute Time";
      const char* dtName3 = "OnScene Time - Received Time";

      //print the status of overall data
      calculateStatsAndPrint("Total", dtName1, &total, 0);
      calculateStatsAndPrint("Total", dtName2, &total, 1);
      calculateStatsAndPrint("Total", dtName3, &total, 2);

      //print the first region stat
      calculateStatsAndPrint(subFieldName1, dtName1, &region1, 0);
      calculateStatsAndPrint(subFieldName1, dtName2, &region1, 1);
      calculateStatsAndPrint(subFieldName1, dtName3, &region1, 2);

      //Print the stat of second region
      calculateStatsAndPrint(subFieldName2, dtName1, &region2, 0);
      calculateStatsAndPrint(subFieldName2, dtName2, &region2, 1);
      calculateStatsAndPrint(subFieldName2, dtName3, &region2, 2);

      //**************************************************************
      // DO NOT CHANGE THIS BLOCK
      //Clock output
      clock_gettime(CLOCK_REALTIME, &endTime);
      time_t sec = endTime.tv_sec - startTime.tv_sec;
      long n_sec = endTime.tv_nsec - startTime.tv_nsec;
      if (endTime.tv_nsec < startTime.tv_nsec)
          {
          --sec;
          n_sec = n_sec + 1000000000L;
          }

      printf("Total Time was %ld.%09ld seconds\n", sec, n_sec);
      //**************************************************************


      // ***TO DO *** cleanup
}

//Crate a new  header structure
Header* headerCreate() {

    Header* header = (Header*) malloc(sizeof(Header));
    header->length = 0;
    header->fields = NULL;
    header->capacity = 0;

    return header;
}

// Creates a new header field with default values
HeaderField* headerFieldCreate() {
    HeaderField* field = (HeaderField*) malloc(sizeof(HeaderField));
    field->width = 0;
    field->name[0] = '\0';
}

//This function will read the header file and create its structure
Header* headerLoad(const char* filename) {
    int handle = open(filename, O_RDONLY);
    if (handle == -1) {
        printErrorAndExit("readHeader: Cannot open file");
    }

    Header* header = headerCreate();

    char*   line = NULL;
    int     lineLength = 0;
    int     eof = 0;
    int     recordLength = 0;

    while (1) {
        
        line = readLine(handle, &lineLength, &eof);

        if (eof) {
            break; // reached end of file
        }

        if (!lineLength) {
            continue;  // skip empty lines
        }

        // A line in header file is of format <width>: <name>
        char* width = strtok(line, ":");
        char* name = strtok(NULL, "");
        
        // Trim whitespaces from width and name 
        width = trimWhiteSpacesInPlace(width);
        name = trimWhiteSpacesInPlace(name);

        // Create a header field 
        HeaderField* field = headerFieldCreate();
        field->width = atoi(width);
        strcpy(field->name, name);

        recordLength += field->width;

        // Insert field into header
        headerInsertField(header, field);

        free(line);
    }

    header->recordLength = recordLength; //Save total record

    close(handle);
    return header;
}

//Function to add field to header
void headerInsertField(Header* header, HeaderField* field) {
    //Check if more space in field array
    if (header->length >= header->capacity) {
        int newCapacity = header->capacity;
        if (newCapacity <= 0) {
            newCapacity = 1;  //start with space for 1 field
        }
        else {
            newCapacity *= 2;
        }

        HeaderField** fields = (HeaderField**) realloc(header->fields, sizeof(HeaderField*) * newCapacity);
        if (!fields) {
            printErrorAndExit("headerInsertField: failed to perform a realloc");
        }

        header->fields = fields;
        header->capacity = newCapacity;
    }
    //Adds new field at end
    header->fields[header->length] = field;
    header->length += 1;
}

//This function will clear memory used in header
void headerFree(Header* header) {
    for (int i = 0; i < header->length; i++) {
        free(header->fields[i]);
    }
    free(header->fields);
    //free header itself
    free(header);
}


/**
 * Reads a line from the file handle and returns it.
 * The length of the line is saved into returnLineLength. 
 * To differentiate between zero length lines and 
 * no more lines in file parameter returnEOF is set to 1 to denote no more lines in the file, 
 * and returnEOF is set to 0, if there is still more data in the file.
 */
char* readLine(int fileHandle, int* returnLineLength, int* returnEOF) {

    char* buffer = NULL;
    int   bufferCapacity = 0;
    int   bufferLength = 0;

    while (1) {

        // Read a character (1 byte) from the file.
        char tmp = 0;
        ssize_t nBytes = read(fileHandle, &tmp, 1);
        if (nBytes == -1) {
            printErrorAndExit("readLine: failed to read a byte from the file");
        }

        //Stop when hit new line or EOF
        if (nBytes == 0 || tmp == '\n') {
            *returnEOF = (bufferLength == 0 && nBytes == 0);
            break;
        }

        // Check if there is a space to push this new character into the buffer.
        // Incase the buffer capacity is exhausted, will double the size of the buffer. 
        if (bufferLength + 1 >= bufferCapacity) {
            if (bufferCapacity) {
                bufferCapacity *= 2;
            }
            else {
                bufferCapacity = 2;
            }

            buffer = realloc(buffer, bufferCapacity);
            if (!buffer) {
                printErrorAndExit("Failed toperform a realloc");
            }
        }

        // add the character into the buffer.
        buffer[bufferLength] = tmp;
        bufferLength += 1;
        buffer[bufferLength] = '\0';
    }


    *returnLineLength = bufferLength;
    return buffer;
}

// Removes spaces and tabs from beginning and end of a string
char* trimWhiteSpacesInPlace(char *buffer) {

    while (*buffer) {
        if (isspace(*buffer)) {
            buffer += 1;
        }
        else {
            break;
        }
    }

    int lastIndex = (int)strlen(buffer) - 1;
    while (lastIndex >= 0) {
        char lastCharacter = buffer[lastIndex];
        if (isspace(lastCharacter)) {
            buffer[lastIndex] = '\0';  // replace space with end-of-string
            lastIndex -= 1;
        }
        else {
            break;    
        }
    }
    
    return buffer;
}
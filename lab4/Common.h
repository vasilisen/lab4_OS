#pragma once
const int MSG_LEN = 20;  
struct Header
{
    int tail;       
    int capacity;   
};

#define MUTEX_NAME      "LabSenderMutex"   
#define FULL_SEM_NAME   "LabFullSem"       
#define EMPTY_SEM_NAME  "LabEmptySem"      
#define READY_EVENT     "LabReadyEvent"    
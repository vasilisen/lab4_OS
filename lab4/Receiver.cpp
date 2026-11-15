#include <windows.h>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdlib>
#include "common.h"

using namespace std;

const char* ENV_NAME = "Ivanov";

bool getFileName(string& fileName)
{
    cout << "1 - enter file name from console" << endl;
    cout << "2 - get file name from environment variable" << endl;
    int choice;
    cin >> choice;

    if (choice == 1)
    {
        cout << "File name: ";
        cin >> fileName;
        return true;
    }

    char* buffer = nullptr;
    size_t size = 0;
    _dupenv_s(&buffer, &size, ENV_NAME);

    if (buffer == nullptr)   
    {
        cout << "Environment variable '" << ENV_NAME << "' does not exist!" << endl;
        return false;
    }

    fileName = buffer;
    free(buffer);           
    return true;
}

int main()
{
    string fileName;
    if (!getFileName(fileName))
        return 1;

    int count;
    cout << "Number of records in file: ";
    cin >> count;

    {
        ofstream file(fileName, ios::binary);
        Header h;
        h.tail = 0;
        h.capacity = count;
        file.write((char*)&h, sizeof(h));

        char empty[MSG_LEN] = { 0 };
        for (int i = 0; i < count; i++)
            file.write(empty, MSG_LEN);
    }

    int senderCount;
    cout << "Number of Sender processes: ";
    cin >> senderCount;

    HANDLE hMutex = CreateMutexA(NULL, FALSE, MUTEX_NAME);
    HANDLE hFull = CreateSemaphoreA(NULL, 0, count, FULL_SEM_NAME);      
    HANDLE hEmpty = CreateSemaphoreA(NULL, count, count, EMPTY_SEM_NAME); 

    vector<HANDLE> readyEvents;   
    vector<HANDLE> processes;    

    for (int i = 0; i < senderCount; i++)
    {
        string eventName = string(READY_EVENT) + to_string(i);
        HANDLE hEvent = CreateEventA(NULL, TRUE, FALSE, eventName.c_str());
        readyEvents.push_back(hEvent);

        string cmd = "Sender.exe " + fileName + " " + to_string(i);

        STARTUPINFOA si = { sizeof(si) };
        PROCESS_INFORMATION pi;
        if (CreateProcessA(NULL, &cmd[0], NULL, NULL, FALSE,
            CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi))
        {
            processes.push_back(pi.hProcess);
            CloseHandle(pi.hThread);
        }
        else
        {
            cout << "Cannot start Sender " << i << endl;
        }
    }

    WaitForMultipleObjects((DWORD)readyEvents.size(), readyEvents.data(), TRUE, INFINITE);
    cout << "All senders are ready" << endl;

    int head = 0;   
    while (true)
    {
        cout << "1 - read message, 0 - exit: ";
        int cmd;
        cin >> cmd;
        if (cmd == 0)
            break;

        cout << "Waiting for message..." << endl;
        WaitForSingleObject(hFull, INFINITE);

        char msg[MSG_LEN];
        ifstream file(fileName, ios::binary);
        file.seekg(sizeof(Header) + head * MSG_LEN);
        file.read(msg, MSG_LEN);
        file.close();

        cout << "Message: " << msg << endl;

        head = (head + 1) % count;           
        ReleaseSemaphore(hEmpty, 1, NULL);   
    }

    for (HANDLE h : readyEvents) CloseHandle(h);
    for (HANDLE h : processes) CloseHandle(h);
    CloseHandle(hMutex);
    CloseHandle(hFull);
    CloseHandle(hEmpty);
    return 0;
}
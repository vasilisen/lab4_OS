#include <windows.h>
#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include "common.h"

using namespace std;

int main(int argc, char* argv[])
{
    if (argc < 3)
    {
        cout << "Usage: Sender.exe <file> <number>" << endl;
        return 1;
    }

    string fileName = argv[1];
    string number = argv[2];

    HANDLE hMutex = OpenMutexA(MUTEX_ALL_ACCESS, FALSE, MUTEX_NAME);
    HANDLE hFull = OpenSemaphoreA(SEMAPHORE_ALL_ACCESS, FALSE, FULL_SEM_NAME);
    HANDLE hEmpty = OpenSemaphoreA(SEMAPHORE_ALL_ACCESS, FALSE, EMPTY_SEM_NAME);
    string eventName = string(READY_EVENT) + number;
    HANDLE hReady = OpenEventA(EVENT_ALL_ACCESS, FALSE, eventName.c_str());

    if (!hMutex || !hFull || !hEmpty || !hReady)
    {
        cout << "Cannot open synchronization objects" << endl;
        return 1;
    }

    SetEvent(hReady);

    while (true)
    {
        cout << "1 - send message, 0 - exit: ";
        int cmd;
        cin >> cmd;
        if (cmd == 0)
            break;

        cout << "Message (less than 20 chars): ";
        string text;
        cin >> text;

        char msg[MSG_LEN] = { 0 };
        strncpy_s(msg, text.c_str(), MSG_LEN - 1);   

        WaitForSingleObject(hEmpty, INFINITE);

        WaitForSingleObject(hMutex, INFINITE);

        fstream file(fileName, ios::in | ios::out | ios::binary);

        Header h;
        file.read((char*)&h, sizeof(h));

        file.seekp(sizeof(Header) + h.tail * MSG_LEN);
        file.write(msg, MSG_LEN);

        h.tail = (h.tail + 1) % h.capacity;
        file.seekp(0);
        file.write((char*)&h, sizeof(h));
        file.close();

        ReleaseMutex(hMutex);

        ReleaseSemaphore(hFull, 1, NULL);

        cout << "Sent" << endl;
    }

    CloseHandle(hMutex);
    CloseHandle(hFull);
    CloseHandle(hEmpty);
    CloseHandle(hReady);
    return 0;
}
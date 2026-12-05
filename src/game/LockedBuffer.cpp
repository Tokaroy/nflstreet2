/* A heap buffer guarded by a lock, freed on destruction: the in-memory log that the debug build
   fills with formatted lines and writes out as LogMemFile_h<hour>_m<minute>_s<second>_<ms>.log. */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "dolphin/os.h"
#include "engine/MemAlloc.h"
#include "engine/SysCriticalSection.h"

extern "C" {
int FileOpenWriteStream(const char *pName);
int FilePerformWrite(int handle, int pos, void *pBuffer, int size);
int FileCloseStream(int handle);
}

/* Buffer owned by LockedBuffer; FreeBuffer releases it. */
struct LockedBufferData {
    bool IsOpen() const { return mpData != 0; }

    void *mpData;
    int mUnknown4;
    int mUnknown8;
    unsigned char mUnknownC;
};

class LockedBuffer {
public:
    virtual ~LockedBuffer();
    void FreeBuffer();
    bool Alloc(int size);
    void Print(const char *pFormat, ...);
    void Append(const char *pText);
    bool WriteFile(const char *pName);

    LockedBufferData mBuffer;
    SysCriticalSection_t mLock;
};

/* Opens the log file pName for writing on the host. */
static int _LockedBufferOpenFile(const char *pName)
{
    char path[100];

    sprintf(path, "%s%s", "", pName);
    return FileOpenWriteStream(path);
}

/* Writes the NUL-separated lines of pText, each followed by a carriage return and line feed. */
static bool _LockedBufferWriteLines(int handle, char *pText, int size)
{
    int pos = 0;
    int i;
    int length;

    for (i = 0; i < size; i++) {
        if (pText[i] == '\n') {
            pText[i] = 0;
        }
    }
    while (size > 0) {
        length = strlen(pText);
        if (FilePerformWrite(handle, pos, pText, length) == length) {
            pos += length;
            FilePerformWrite(handle, pos, (void *)"\r\n", 2);
            pos += 2;
        }
        size -= length + 1;
        pText += length + 1;
        if (length == 0) {
            while (size > 0 && *pText == 0) {
                pText++;
                size--;
            }
        }
    }
    return true;
}

bool LockedBuffer::Alloc(int size)
{
    SysEnterCriticalSectionFunc(&mLock);
    mBuffer.mUnknownC = 0;
    mBuffer.mpData = MemAllocMem(size, 0, 0);
    if (mBuffer.mpData) {
        mBuffer.mUnknown4 = (int)mBuffer.mpData;
        mBuffer.mUnknown8 = (int)mBuffer.mpData + size;
    }
    SysExitCriticalSectionFunc(&mLock);
    return mBuffer.mpData != 0;
}

void LockedBuffer::Append(const char *pText)
{
    SysEnterCriticalSectionFunc(&mLock);
    if (!mBuffer.mUnknownC && mBuffer.mpData) {
        if ((unsigned int)(mBuffer.mUnknown4 + strlen(pText)) >= (unsigned int)mBuffer.mUnknown8) {
            memset((void *)mBuffer.mUnknown4, 0, mBuffer.mUnknown8 - mBuffer.mUnknown4);
            mBuffer.mUnknown4 = (int)mBuffer.mpData;
        }
        mBuffer.mUnknown4 += sprintf((char *)mBuffer.mUnknown4, "%s", pText);
    }
    SysExitCriticalSectionFunc(&mLock);
}

void LockedBuffer::Print(const char *pFormat, ...)
{
    char text[1024];
    va_list args;

    va_start(args, pFormat);
    vsprintf(text, pFormat, args);
    va_end(args);
    Append(text);
}

bool LockedBuffer::WriteFile(const char *pName)
{
    char name[512];
    OSCalendarTime time;
    int handle;

    SysEnterCriticalSectionFunc(&mLock);
    mBuffer.mUnknownC = 1;
    SysExitCriticalSectionFunc(&mLock);
    if (pName == 0) {
        OSTicksToCalendarTime(OSGetTime(), &time);
        sprintf(name, "LogMemFile_h%02d_m%02d_s%02d_%02d.log", time.hour, time.min, time.sec, time.msec);
        pName = name;
    }
    handle = _LockedBufferOpenFile(pName);
    if (handle < 0) {
        return false;
    }
    _LockedBufferWriteLines(handle, (char *)mBuffer.mUnknown4, mBuffer.mUnknown8 - mBuffer.mUnknown4);
    _LockedBufferWriteLines(handle, (char *)mBuffer.mpData, mBuffer.mUnknown4 - (int)mBuffer.mpData);
    FileCloseStream(handle);
    return true;
}

LockedBuffer::~LockedBuffer()
{
    if (mBuffer.IsOpen()) {
        FreeBuffer();
    }
    SysShutdownCriticalSectionFunc(&mLock);
}

void LockedBuffer::FreeBuffer()
{
    SysEnterCriticalSectionFunc(&mLock);
    if (mBuffer.IsOpen()) {
        MemFree(mBuffer.mpData);
        mBuffer.mUnknown8 = 0;
        mBuffer.mUnknown4 = 0;
        mBuffer.mpData = 0;
        mBuffer.mUnknownC = 0;
    }
    SysExitCriticalSectionFunc(&mLock);
}

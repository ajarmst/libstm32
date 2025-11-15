#ifndef BUTTONH
#define BUTTONH

//My button service, typically added to the systic server with 
// appropriate frequency for software debouncing resolution 
// (5-10 ms)
int btnServer(int val);

#endif
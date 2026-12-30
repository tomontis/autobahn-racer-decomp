// ALIBI's application functions (alibiapp.cpp, alibiobject.cpp; in the driver vdwindow.cpp, vdimgerr.cpp).
#ifndef ALIBI_H
#define ALIBI_H
#ifdef _WINDEF_                 /* with <windows.h> before it */
HWND App_GetWindow();                                       // orig 0x42CE90
#endif
void App_Show(int show);                                    // orig 0x42CB60
void App_Splash();                                          // orig 0x42CEF0: makes two windows, pumps messages and removes them again
void WindowList_Destroy();                                  // orig 0x42D020
const char *Alibi_Copyright();                              // orig 0x42BC70
int Cpu_HasMMX();
#endif

// Matching decompilation: ALIBI's object base and the application start-up (platform library, /Ox /Oa; orig
// 0x42BC30-0x42C4FF: the rectangle normaliser, the copyright banner, its random numbers, the objects' error state; the
// command-line split, the MMX and DirectX probes, the console, the application object and its system queries). One
// object in the original: its .data is the banner and the seed, then the object base's literals, then those of the
// command line, the console, the DirectX probes and AppInfo's constructor; the window functions' data (the palette
// first) is the next object's (alibiapp.cpp). Visual C++ 6.0 SP4, compared with ar.bin by tools/matching/cmpfn.py.
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include <iostream.h>
#include "rect.h"
#include "image.h"
#include "appinfo.h"

extern "C" const Guid IID_IDirectDraw2;                     // 0x4762A8 (defined below)
extern "C" const Guid IID_IDirectDrawSurface3;              // 0x4762F8

// The DirectX GUIDs, defined here as an INITGUID include of DirectX 7's ddraw.h, dinput.h, dplay.h and dplobby.h
// defines them (orig 0x476268-0x476857, this object's .rdata: DirectDraw's 16, DirectInput's 45, then DirectPlay's and
// its lobby's 34; values from ar.bin). The other ALIBI files take theirs from here (the original linked no dxguid.lib
// member). Names: the VC6 headers' where they have the GUID, else its address (newer than those headers; nothing refers
// to them).
extern "C" const Guid CLSID_DirectDraw = { 0xD7B70EE0, 0x4340, 0x11CF, { 0xB0, 0x63, 0x00, 0x20, 0xAF, 0xC2, 0xCD, 0x35 } };  // 0x476268
extern "C" const Guid g_guid_476278 = { 0x3C305196, 0x50DB, 0x11D3, { 0x9C, 0xFE, 0x00, 0xC0, 0x4F, 0xD9, 0x30, 0xC5 } };  // 0x476278
extern "C" const Guid CLSID_DirectDrawClipper = { 0x593817A0, 0x7DB3, 0x11CF, { 0xA2, 0xDE, 0x00, 0xAA, 0x00, 0xB9, 0x33, 0x56 } };  // 0x476288
extern "C" const Guid IID_IDirectDraw = { 0x6C14DB80, 0xA733, 0x11CE, { 0xA5, 0x21, 0x00, 0x20, 0xAF, 0x0B, 0xE5, 0x60 } };  // 0x476298
extern "C" const Guid IID_IDirectDraw2 = { 0xB3A6F3E0, 0x2B43, 0x11CF, { 0xA2, 0xDE, 0x00, 0xAA, 0x00, 0xB9, 0x33, 0x56 } };  // 0x4762A8
extern "C" const Guid g_guid_4762B8 = { 0x9C59509A, 0x39BD, 0x11D1, { 0x8C, 0x4A, 0x00, 0xC0, 0x4F, 0xD9, 0x30, 0xC5 } };  // 0x4762B8
extern "C" const Guid g_guid_4762C8 = { 0x15E65EC0, 0x3B9C, 0x11D2, { 0xB9, 0x2F, 0x00, 0x60, 0x97, 0x97, 0xEA, 0x5B } };  // 0x4762C8
extern "C" const Guid IID_IDirectDrawSurface = { 0x6C14DB81, 0xA733, 0x11CE, { 0xA5, 0x21, 0x00, 0x20, 0xAF, 0x0B, 0xE5, 0x60 } };  // 0x4762D8
extern "C" const Guid IID_IDirectDrawSurface2 = { 0x57805885, 0x6EEC, 0x11CF, { 0x94, 0x41, 0xA8, 0x23, 0x03, 0xC1, 0x0E, 0x27 } };  // 0x4762E8
extern "C" const Guid IID_IDirectDrawSurface3 = { 0xDA044E00, 0x69B2, 0x11D0, { 0xA1, 0xD5, 0x00, 0xAA, 0x00, 0xB8, 0xDF, 0xBB } };  // 0x4762F8
extern "C" const Guid g_guid_476308 = { 0x0B2B8630, 0xAD35, 0x11D0, { 0x8E, 0xA6, 0x00, 0x60, 0x97, 0x97, 0xEA, 0x5B } };  // 0x476308
extern "C" const Guid g_guid_476318 = { 0x06675A80, 0x3B9B, 0x11D2, { 0xB9, 0x2F, 0x00, 0x60, 0x97, 0x97, 0xEA, 0x5B } };  // 0x476318
extern "C" const Guid IID_IDirectDrawPalette = { 0x6C14DB84, 0xA733, 0x11CE, { 0xA5, 0x21, 0x00, 0x20, 0xAF, 0x0B, 0xE5, 0x60 } };  // 0x476328
extern "C" const Guid IID_IDirectDrawClipper = { 0x6C14DB85, 0xA733, 0x11CE, { 0xA5, 0x21, 0x00, 0x20, 0xAF, 0x0B, 0xE5, 0x60 } };  // 0x476338
extern "C" const Guid IID_IDirectDrawColorControl = { 0x4B9F0EE0, 0x0D7E, 0x11D0, { 0x9B, 0x06, 0x00, 0xA0, 0xC9, 0x03, 0xA3, 0xB8 } };  // 0x476348
extern "C" const Guid g_guid_476358 = { 0x69C11C3E, 0xB46B, 0x11D1, { 0xAD, 0x7A, 0x00, 0xC0, 0x4F, 0xC2, 0x9B, 0x4E } };  // 0x476358
extern "C" const Guid CLSID_DirectInput = { 0x25E609E0, 0xB259, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x476368
extern "C" const Guid CLSID_DirectInputDevice = { 0x25E609E1, 0xB259, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x476378
extern "C" const Guid IID_IDirectInputA = { 0x89521360, 0xAA8A, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x476388
extern "C" const Guid IID_IDirectInputW = { 0x89521361, 0xAA8A, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x476398
extern "C" const Guid IID_IDirectInput2A = { 0x5944E662, 0xAA8A, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x4763A8
extern "C" const Guid IID_IDirectInput2W = { 0x5944E663, 0xAA8A, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x4763B8
extern "C" const Guid g_guid_4763C8 = { 0x9A4CB684, 0x236D, 0x11D3, { 0x8E, 0x9D, 0x00, 0xC0, 0x4F, 0x68, 0x44, 0xAE } };  // 0x4763C8
extern "C" const Guid g_guid_4763D8 = { 0x9A4CB685, 0x236D, 0x11D3, { 0x8E, 0x9D, 0x00, 0xC0, 0x4F, 0x68, 0x44, 0xAE } };  // 0x4763D8
extern "C" const Guid IID_IDirectInputDeviceA = { 0x5944E680, 0xC92E, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x4763E8
extern "C" const Guid IID_IDirectInputDeviceW = { 0x5944E681, 0xC92E, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x4763F8
extern "C" const Guid IID_IDirectInputDevice2A = { 0x5944E682, 0xC92E, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x476408
extern "C" const Guid IID_IDirectInputDevice2W = { 0x5944E683, 0xC92E, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x476418
extern "C" const Guid IID_IDirectInputEffect = { 0xE7E1F7C0, 0x88D2, 0x11D0, { 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35 } };  // 0x476428
extern "C" const Guid g_guid_476438 = { 0x57D7C6BC, 0x2356, 0x11D3, { 0x8E, 0x9D, 0x00, 0xC0, 0x4F, 0x68, 0x44, 0xAE } };  // 0x476438
extern "C" const Guid g_guid_476448 = { 0x57D7C6BD, 0x2356, 0x11D3, { 0x8E, 0x9D, 0x00, 0xC0, 0x4F, 0x68, 0x44, 0xAE } };  // 0x476448
extern "C" const Guid GUID_XAxis = { 0xA36D02E0, 0xC9F3, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x476458
extern "C" const Guid GUID_YAxis = { 0xA36D02E1, 0xC9F3, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x476468
extern "C" const Guid GUID_ZAxis = { 0xA36D02E2, 0xC9F3, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x476478
extern "C" const Guid GUID_RxAxis = { 0xA36D02F4, 0xC9F3, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x476488
extern "C" const Guid GUID_RyAxis = { 0xA36D02F5, 0xC9F3, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x476498
extern "C" const Guid GUID_RzAxis = { 0xA36D02E3, 0xC9F3, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x4764A8
extern "C" const Guid GUID_Slider = { 0xA36D02E4, 0xC9F3, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x4764B8
extern "C" const Guid GUID_Button = { 0xA36D02F0, 0xC9F3, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x4764C8
extern "C" const Guid GUID_Key = { 0x55728220, 0xD33C, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x4764D8
extern "C" const Guid GUID_POV = { 0xA36D02F2, 0xC9F3, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x4764E8
extern "C" const Guid GUID_Unknown = { 0xA36D02F3, 0xC9F3, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x4764F8
extern "C" const Guid GUID_SysMouse = { 0x6F1D2B60, 0xD5A0, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x476508
extern "C" const Guid GUID_SysKeyboard = { 0x6F1D2B61, 0xD5A0, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x476518
extern "C" const Guid GUID_Joystick = { 0x6F1D2B70, 0xD5A0, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x476528
extern "C" const Guid g_guid_476538 = { 0x6F1D2B80, 0xD5A0, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x476538
extern "C" const Guid g_guid_476548 = { 0x6F1D2B81, 0xD5A0, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x476548
extern "C" const Guid g_guid_476558 = { 0x6F1D2B82, 0xD5A0, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x476558
extern "C" const Guid g_guid_476568 = { 0x6F1D2B83, 0xD5A0, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };  // 0x476568
extern "C" const Guid GUID_ConstantForce = { 0x13541C20, 0x8E33, 0x11D0, { 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35 } };  // 0x476578
extern "C" const Guid GUID_RampForce = { 0x13541C21, 0x8E33, 0x11D0, { 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35 } };  // 0x476588
extern "C" const Guid GUID_Square = { 0x13541C22, 0x8E33, 0x11D0, { 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35 } };  // 0x476598
extern "C" const Guid GUID_Sine = { 0x13541C23, 0x8E33, 0x11D0, { 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35 } };  // 0x4765A8
extern "C" const Guid GUID_Triangle = { 0x13541C24, 0x8E33, 0x11D0, { 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35 } };  // 0x4765B8
extern "C" const Guid GUID_SawtoothUp = { 0x13541C25, 0x8E33, 0x11D0, { 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35 } };  // 0x4765C8
extern "C" const Guid GUID_SawtoothDown = { 0x13541C26, 0x8E33, 0x11D0, { 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35 } };  // 0x4765D8
extern "C" const Guid GUID_Spring = { 0x13541C27, 0x8E33, 0x11D0, { 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35 } };  // 0x4765E8
extern "C" const Guid GUID_Damper = { 0x13541C28, 0x8E33, 0x11D0, { 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35 } };  // 0x4765F8
extern "C" const Guid GUID_Inertia = { 0x13541C29, 0x8E33, 0x11D0, { 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35 } };  // 0x476608
extern "C" const Guid GUID_Friction = { 0x13541C2A, 0x8E33, 0x11D0, { 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35 } };  // 0x476618
extern "C" const Guid GUID_CustomForce = { 0x13541C2B, 0x8E33, 0x11D0, { 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35 } };  // 0x476628
extern "C" const Guid IID_IDirectPlay2 = { 0x2B74F7C0, 0x9154, 0x11CF, { 0xA9, 0xCD, 0x00, 0xAA, 0x00, 0x68, 0x86, 0xE3 } };  // 0x476638
extern "C" const Guid IID_IDirectPlay2A = { 0x9D460580, 0xA822, 0x11CF, { 0x96, 0x0C, 0x00, 0x80, 0xC7, 0x53, 0x4E, 0x82 } };  // 0x476648
extern "C" const Guid IID_IDirectPlay3 = { 0x133EFE40, 0x32DC, 0x11D0, { 0x9C, 0xFB, 0x00, 0xA0, 0xC9, 0x0A, 0x43, 0xCB } };  // 0x476658
extern "C" const Guid IID_IDirectPlay3A = { 0x133EFE41, 0x32DC, 0x11D0, { 0x9C, 0xFB, 0x00, 0xA0, 0xC9, 0x0A, 0x43, 0xCB } };  // 0x476668
extern "C" const Guid g_guid_476678 = { 0x0AB1C530, 0x4745, 0x11D1, { 0xA7, 0xA1, 0x00, 0x00, 0xF8, 0x03, 0xAB, 0xFC } };  // 0x476678
extern "C" const Guid g_guid_476688 = { 0x0AB1C531, 0x4745, 0x11D1, { 0xA7, 0xA1, 0x00, 0x00, 0xF8, 0x03, 0xAB, 0xFC } };  // 0x476688
extern "C" const Guid CLSID_DirectPlay = { 0xD1EB6D20, 0x8923, 0x11D0, { 0x9D, 0x97, 0x00, 0xA0, 0xC9, 0x0A, 0x43, 0xCB } };  // 0x476698
extern "C" const Guid DPSPGUID_IPX = { 0x685BC400, 0x9D2C, 0x11CF, { 0xA9, 0xCD, 0x00, 0xAA, 0x00, 0x68, 0x86, 0xE3 } };  // 0x4766A8
extern "C" const Guid DPSPGUID_TCPIP = { 0x36E95EE0, 0x8577, 0x11CF, { 0x96, 0x0C, 0x00, 0x80, 0xC7, 0x53, 0x4E, 0x82 } };  // 0x4766B8
extern "C" const Guid DPSPGUID_SERIAL = { 0x0F1D6860, 0x88D9, 0x11CF, { 0x9C, 0x4E, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };  // 0x4766C8
extern "C" const Guid DPSPGUID_MODEM = { 0x44EAA760, 0xCB68, 0x11CF, { 0x9C, 0x4E, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };  // 0x4766D8
extern "C" const Guid IID_IDirectPlay = { 0x5454E9A0, 0xDB65, 0x11CE, { 0x92, 0x1C, 0x00, 0xAA, 0x00, 0x6C, 0x49, 0x72 } };  // 0x4766E8
extern "C" const Guid IID_IDirectPlayLobby = { 0xAF465C71, 0x9588, 0x11CF, { 0xA0, 0x20, 0x00, 0xAA, 0x00, 0x61, 0x57, 0xAC } };  // 0x4766F8
extern "C" const Guid IID_IDirectPlayLobbyA = { 0x26C66A70, 0xB367, 0x11CF, { 0xA0, 0x24, 0x00, 0xAA, 0x00, 0x61, 0x57, 0xAC } };  // 0x476708
extern "C" const Guid IID_IDirectPlayLobby2 = { 0x0194C220, 0xA303, 0x11D0, { 0x9C, 0x4F, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };  // 0x476718
extern "C" const Guid IID_IDirectPlayLobby2A = { 0x1BB4AF80, 0xA303, 0x11D0, { 0x9C, 0x4F, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };  // 0x476728
extern "C" const Guid g_guid_476738 = { 0x2DB72490, 0x652C, 0x11D1, { 0xA7, 0xA8, 0x00, 0x00, 0xF8, 0x03, 0xAB, 0xFC } };  // 0x476738
extern "C" const Guid g_guid_476748 = { 0x2DB72491, 0x652C, 0x11D1, { 0xA7, 0xA8, 0x00, 0x00, 0xF8, 0x03, 0xAB, 0xFC } };  // 0x476748
extern "C" const Guid CLSID_DirectPlayLobby = { 0x2FE8F810, 0xB2A5, 0x11D0, { 0xA7, 0x87, 0x00, 0x00, 0xF8, 0x03, 0xAB, 0xFC } };  // 0x476758
extern "C" const Guid DPLPROPERTY_MessagesSupported = { 0x762CCDA1, 0xD916, 0x11D0, { 0xBA, 0x39, 0x00, 0xC0, 0x4F, 0xD7, 0xED, 0x67 } };  // 0x476768
extern "C" const Guid DPLPROPERTY_LobbyGuid = { 0xF56920A0, 0xD218, 0x11D0, { 0xBA, 0x39, 0x00, 0xC0, 0x4F, 0xD7, 0xED, 0x67 } };  // 0x476778
extern "C" const Guid DPLPROPERTY_PlayerGuid = { 0xB4319322, 0xD20D, 0x11D0, { 0xBA, 0x39, 0x00, 0xC0, 0x4F, 0xD7, 0xED, 0x67 } };  // 0x476788
extern "C" const Guid DPLPROPERTY_PlayerScore = { 0x48784000, 0xD219, 0x11D0, { 0xBA, 0x39, 0x00, 0xC0, 0x4F, 0xD7, 0xED, 0x67 } };  // 0x476798
extern "C" const Guid DPAID_TotalSize = { 0x1318F560, 0x912C, 0x11D0, { 0x9D, 0xAA, 0x00, 0xA0, 0xC9, 0x0A, 0x43, 0xCB } };  // 0x4767A8
extern "C" const Guid DPAID_ServiceProvider = { 0x07D916C0, 0xE0AF, 0x11CF, { 0x9C, 0x4E, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };  // 0x4767B8
extern "C" const Guid DPAID_LobbyProvider = { 0x59B95640, 0x9667, 0x11D0, { 0xA7, 0x7D, 0x00, 0x00, 0xF8, 0x03, 0xAB, 0xFC } };  // 0x4767C8
extern "C" const Guid DPAID_Phone = { 0x78EC89A0, 0xE0AF, 0x11CF, { 0x9C, 0x4E, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };  // 0x4767D8
extern "C" const Guid DPAID_PhoneW = { 0xBA5A7A70, 0x9DBF, 0x11D0, { 0x9C, 0xC1, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };  // 0x4767E8
extern "C" const Guid DPAID_Modem = { 0xF6DCC200, 0xA2FE, 0x11D0, { 0x9C, 0x4F, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };  // 0x4767F8
extern "C" const Guid DPAID_ModemW = { 0x01FD92E0, 0xA2FF, 0x11D0, { 0x9C, 0x4F, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };  // 0x476808
extern "C" const Guid DPAID_INet = { 0xC4A54DA0, 0xE0AF, 0x11CF, { 0x9C, 0x4E, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };  // 0x476818
extern "C" const Guid DPAID_INetW = { 0xE63232A0, 0x9DBF, 0x11D0, { 0x9C, 0xC1, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };  // 0x476828
extern "C" const Guid g_guid_476838 = { 0xE4524541, 0x8EA5, 0x11D1, { 0x8A, 0x96, 0x00, 0x60, 0x97, 0xB0, 0x14, 0x11 } };  // 0x476838
extern "C" const Guid DPAID_ComPort = { 0xF2F0CE00, 0xE0AF, 0x11CF, { 0x9C, 0x4E, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };  // 0x476848
#include "ddrawtypes.h"
typedef long (__stdcall *DirectDrawCreateFn)(Guid *driver, IDirectDraw **dd, void *outer);
#include "alibi.h"

char g_alibi_copyright[91] = " ALIBI Copyright 1997 by Jukka T. Liimatta and T. Mannfred Carlsson. All Rights Reserved. ";    // 0x481A98 " ALIBI Copyright 1997 by ..."
int g_alibi_seed = 1;            // 0x481AF4 (1 at start)

// orig 0x42BC30: the rectangle with left <= right and top <= bottom (the image's sub-image and tiling use it)
Rect Normalize(Rect r)
{
    if (r.left > r.right) {
        int t = r.left;
        r.left = r.right;
        r.right = t;
    }
    if (r.top > r.bottom) {
        int t = r.top;
        r.top = r.bottom;
        r.bottom = t;
    }
    return r;
}

// orig 0x42BC70
const char *Alibi_Copyright()
{
    return g_alibi_copyright;
}

// orig 0x42BC80: the C library's generator, with its own seed
int Alibi_Rand()
{
    g_alibi_seed = g_alibi_seed * 214013 + 2531011;
    return (g_alibi_seed >> 16) & 0x7FFF;
}

// orig 0x42BCB0
const char *Object::NoErrors()
{
    return "No errors have occured.";
}

// orig 0x42BCC0: the tail call is a jmp
const char *Object::ErrorText()
{
    return NoErrors();
}

// orig 0x42BCD0: also checks a letter of the banner (prints it when it was changed)
int Object::IsOk()
{
    if (g_alibi_copyright[5] != 'I') cout << "I";
    return error == 0;
}

// orig 0x42BD00
int Object::IsError()
{
    if (g_alibi_copyright[27] != 'k') cout << "k";
    return error != 0;
}

// ---- the application start-up (orig 0x42BD30)
char g_module_path[0x104];          // 0x5B4E24 argv[0]
int g_unused_5B4F28 = 0;            // 0x5B4F28 nothing refers to it
char *g_cmdline = 0;                // 0x5B4F2C the line's copy the other arguments point into

// orig 0x42BD30: the offset of the next argument: past the current word and the spaces after it (a leading space
// gives an empty first word)
unsigned int Cmd_NextToken(const char *s)
{
    unsigned int i;
    for (i = 0; i < strlen(s); i++)
        if (s[i] == ' ') break;
    for (; i < strlen(s); i++)
        if (s[i] != ' ') break;
    return i;
}

// orig 0x42BD90: argv from the command line: argv[0] the module's path, the others in a copy of the line whose
// spaces become terminators. The path's terminator is written one byte past its own; a changed copyright banner
// prints an "L" (the neighbouring one-letter strings are other functions' tamper marks).
char **Cmd_Parse(int *argc, const char *cmdline)
{
    *argc = 0;
    int count = 0;
    if (cmdline && strlen(cmdline)) {
        g_cmdline = new char[strlen(cmdline) + 1];
        if (!g_cmdline) return 0;
        strcpy(g_cmdline, cmdline);
        char *p = g_cmdline;
        for (unsigned int n = Cmd_NextToken(p); n; n = Cmd_NextToken(p)) {
            p += n;
            count++;
        }
    }
    char **argv = new char *[count + 1];
    if (!argv) return 0;
    unsigned long len = GetModuleFileNameA(0, g_module_path, 0x104);
    if (!len) return 0;
    g_module_path[len + 1] = 0;
    argv[0] = g_module_path;
    if (g_alibi_copyright[2] != 'L') cout << "L";
    if (count > 0) {
        char *p = g_cmdline;
        int k = 1;
        for (unsigned int n = Cmd_NextToken(p); n; n = Cmd_NextToken(p)) {
            argv[k++] = p;
            p += n;
        }
        for (unsigned int i = 0; i < strlen(cmdline); i++)
            if (g_cmdline[i] == ' ') g_cmdline[i] = 0;
    }
    *argc = count + 1;
    return argv;
}

// orig 0x42BF00: MMX present: CPUID 1, EDX bit 23 (0 when CPUID faults; the filter and handler are orig 0x42BF58 and
// 0x42BF5E)
int Cpu_HasMMX()
{
    __try {
        unsigned int features;
        __asm {
            mov eax, 1
            cpuid
            mov features, edx
        }
        return (features >> 23) & 1;
    } __except (1) {
        return 0;
    }
}

// orig 0x42BF80 (only reachable from dead code): App_Splash, then the console (its buffer queried, the result unused)
// titled
void Alibi_InitConsole()
{
    ConsoleInfo info;
    App_Splash();
    void *console = GetStdHandle((unsigned long)-11);
    GetConsoleScreenBufferInfo(console, (CONSOLE_SCREEN_BUFFER_INFO *)&info);
    SetConsoleTitleA("Alibi v1.10");
}

// orig 0x42BFB0: the application's module handle, the exe's
void Alibi_SetInstance(AppInfo *app)
{
    if (app) app->instance = GetModuleHandleA(0);
}

// orig 0x42BFD0: the DirectX version: 0, 0x100 (DirectX 1), 0x200, 0x300, 0x500 or 0x501 (newer), from the system's
// version (platform 4 is the app object's code for NT, where only DirectInput is checked), the DLLs and the DirectDraw
// interfaces they offer. The surface's IDirectDrawSurface3 (and the surface on the DirectX 3 path) is not released, and
// where DINPUT.DLL has no DirectInputCreateA, DDRAW.DLL is freed before the DirectDraw object is released (original
// bugs, kept). Both "newer" cases share one return in the original (a label here; two returns compile to two blocks).
unsigned long DX_GetVersion(int platform, unsigned long nt_version)
{
    if (platform == 4) {
        if (nt_version < 0x400) return 0;
        if ((nt_version & 0xFF00) != 0x400) goto newer;
        HMODULE di = LoadLibraryA("DINPUT.DLL");
        if (!di) return 0x200;
        void *create = (void *)GetProcAddress(di, "DirectInputCreateA");
        FreeLibrary(di);
        return create ? 0x300 : 0x200;
    }
    OsVersionInfo vi;
    vi.size = sizeof vi;
    GetVersionExA((OSVERSIONINFOA *)&vi);
    if ((vi.build & 0xFFFF) > 1353) {
newer:
        return 0x501;
    }
    IDirectDraw *dd = 0;
    IDirectDraw *dd2 = 0;
    DDSurface *surf = 0;
    DDSurface *surf3 = 0;
    HMODULE ddlib = LoadLibraryA("DDRAW.DLL");
    if (!ddlib) return 0;
    DirectDrawCreateFn create = (DirectDrawCreateFn)GetProcAddress(ddlib, "DirectDrawCreate");
    if (!create) {
        FreeLibrary(ddlib);
        return 0;
    }
    if (create(0, &dd, 0)) {
        FreeLibrary(ddlib);
        return 0;
    }
    if (dd->QueryInterface(IID_IDirectDraw2, (void **)&dd2)) {
        dd->Release();
        FreeLibrary(ddlib);
        return 0x100;
    }
    dd2->Release();
    HMODULE di = LoadLibraryA("DINPUT.DLL");
    if (!di) {
        dd->Release();
        FreeLibrary(ddlib);
        return 0x200;
    }
    void *dicreate = (void *)GetProcAddress(di, "DirectInputCreateA");
    FreeLibrary(di);
    if (!dicreate) {
        FreeLibrary(ddlib);
        dd->Release();
        return 0x200;
    }
    SurfaceDesc sd;
    memset(&sd, 0, sizeof sd);
    sd.size = sizeof sd;
    sd.flags = 1;
    sd.caps = 0x200;
    if (dd->SetCooperativeLevel(0, 8)) {
        dd->Release();
        FreeLibrary(ddlib);
        return 0;
    }
    if (dd->CreateSurface(&sd, &surf, 0)) {
        dd->Release();
        FreeLibrary(ddlib);
        return 0;
    }
    if (surf->QueryInterface(IID_IDirectDrawSurface3, (void **)&surf3)) {
        dd->Release();
        FreeLibrary(ddlib);
        return 0x300;
    }
    surf->Release();
    dd->Release();
    FreeLibrary(ddlib);
    return 0x500;
}

unsigned long DX_GetVersion(int platform, unsigned long nt_version);

// orig 0x42C2A0: the system's platform and version (the platform and name left as they were when GetVersionExA fails),
// the CPU class (MMX looked for on a Pentium or an unknown Intel) and the DirectX version
AppInfo::AppInfo()
{
    argc = 0;
    argv = 0;
    instance = 0;
    OsVersionInfo vi;
    vi.size = sizeof vi;
    if (!GetVersionExA((OSVERSIONINFOA *)&vi)) os_version = 0;
    else {
        os_version = ((vi.major & 0xFF) << 8) + (vi.minor & 0xFF);
        switch (vi.platform) {
        case 0:
            platform = 2;
            os_name = "Win32S";
            break;
        case 1:
            platform = 3;
            os_name = "Win32";
            break;
        case 2:
            platform = 4;
            os_name = "WinNT";
            break;
        default:
            platform = 0;
            os_name = 0;
            break;
        }
    }
    SystemInfo si;
    GetSystemInfo((SYSTEM_INFO *)&si);
    switch (si.arch) {
    case 0:
        if (platform == 4) {
            switch (si.level) {
            case 3: cpu = 0; break;
            case 4: cpu = 1; break;
            case 5: cpu = 2; break;
            default: cpu = 7; break;
            }
        } else {
            switch (si.type) {
            case 386: cpu = 0; break;
            case 486: cpu = 1; break;
            case 586: cpu = 2; break;
            default: cpu = 7; break;
            }
        }
        if ((cpu == 2 || cpu == 7) && Cpu_HasMMX()) cpu = 3;
        break;
    case 1: cpu = 6; break;
    case 2: cpu = 4; break;
    case 3: cpu = 5; break;
    default: cpu = 7; break;
    }
    dx_version = DX_GetVersion(platform, os_version);
}

// orig 0x42C420 (not called, nor are the six below): the helper windows destroyed, the arguments and the line's copy freed (neither pointer cleared)
void AppInfo::Shutdown()
{
    WindowList_Destroy();
    delete argv;
    delete g_cmdline;
}

// orig 0x42C450
unsigned long AppInfo::TotalPhys()
{
    MemoryStatus ms;
    ms.size = sizeof ms;
    GlobalMemoryStatus((MEMORYSTATUS *)&ms);
    return ms.total_phys;
}

// orig 0x42C470
unsigned long AppInfo::AvailPhys()
{
    MemoryStatus ms;
    ms.size = sizeof ms;
    GlobalMemoryStatus((MEMORYSTATUS *)&ms);
    return ms.avail_phys;
}

// orig 0x42C490
unsigned long AppInfo::TotalVirtual()
{
    MemoryStatus ms;
    ms.size = sizeof ms;
    GlobalMemoryStatus((MEMORYSTATUS *)&ms);
    return ms.total_virtual;
}

// orig 0x42C4B0
unsigned long AppInfo::AvailVirtual()
{
    MemoryStatus ms;
    ms.size = sizeof ms;
    GlobalMemoryStatus((MEMORYSTATUS *)&ms);
    return ms.avail_virtual;
}

// orig 0x42C4D0 (windows.h's macro makes the method SetConsoleTitleA too, so the API is named with ::)
int AppInfo::SetConsoleTitle(const char *title)
{
    if (!title) return 0;
    ::SetConsoleTitleA(title);
    return 1;
}

// orig 0x42C4F0
void AppInfo::Exit()
{
    exit(1);
}

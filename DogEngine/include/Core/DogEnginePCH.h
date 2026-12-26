#pragma once
#ifndef DOG_PCH_H
#define DOG_PCH_H

#ifdef DOG_ENGINE_EXPORTS
	#define DOG_API __declspec(dllexport)
#else
	#define DOG_API __declspec(dllimport)
#endif

//#pragma comment(lib, "glfw3.lib")

//---------------------- SDL3 ----------------------
#pragma comment(lib, "SDL3.lib")

//---------------------- Vulkan ----------------------
#pragma comment(lib, "vulkan-1.lib")

//--------------- DOG types ----------------------
typedef void DOGvoid;
typedef int DOGint;
typedef unsigned int DOGuint;
typedef short DOGshort;
typedef unsigned short DOGushort;
typedef float DOGfloat;
typedef double DOGdouble;
typedef long DOGlong;
typedef bool DOGbool;
typedef char DOGchar;
typedef long long DOGint64;
typedef unsigned long long DOGuint64;
typedef DOGuint64 DOGsize; //size_t
typedef DOGint DOGBOOL;
typedef unsigned char DOGuint8;
typedef unsigned long DOGulong;

#endif
#ifndef BASESTRUCT_GLOBAL_H
#define BASESTRUCT_GLOBAL_H

#include <QtCore/qglobal.h>

#define BASESTRUCT_LIBRARY 1

#if defined(BASESTRUCT_LIBRARY)
#  define BASESTRUCT_EXPORT Q_DECL_EXPORT
#else
#  define BASESTRUCT_EXPORT Q_DECL_IMPORT
#endif

#if defined(BASESTRUCT_LIBRARY)
#  define STATIC_API __declspec(dllexport)
#else
#  define STATIC_API __declspec(dllimport)
#endif

#endif // BASESTRUCT_GLOBAL_H

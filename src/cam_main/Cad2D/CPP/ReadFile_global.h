#ifndef READFILE_GLOBAL_H
#define READFILE_GLOBAL_H

#include <QtCore/qglobal.h>

#if defined(READFILE_LIBRARY)
#  define READFILE_EXPORT Q_DECL_EXPORT
#else
#  define READFILE_EXPORT Q_DECL_IMPORT
#endif

#endif // READFILE_GLOBAL_H

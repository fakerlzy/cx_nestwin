#ifndef CADNEST_GLOBAL_H
#define CADNEST_GLOBAL_H

#include <QtCore/qglobal.h>
#define CADNEST_LIBRARY 1

#if defined(CADNEST_LIBRARY)
#  define CADNEST_EXPORT Q_DECL_EXPORT
#else
#  define CADNEST_EXPORT Q_DECL_IMPORT
#endif

#endif // CADNEST_GLOBAL_H

#ifndef CADMOTION_GLOBAL_H
#define CADMOTION_GLOBAL_H

#include <QtCore/qglobal.h>

#if defined(CADMOTION_LIBRARY)
#  define CADMOTION_EXPORT Q_DECL_EXPORT
#else
#  define CADMOTION_EXPORT Q_DECL_IMPORT
#endif

#endif // CADMOTION_GLOBAL_H

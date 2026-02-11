/*=============================================================================
        File: rec_filter.h
     Purpose:       
    Revision: $Id: filter.h,v 1.2 2002/05/13 21:07:45 philosophil Exp $
  Created by: Philippe Lavoie          (18 February 1999)
 Modified by: 

 Copyright notice:
          Copyright (C) 1996-1998 Philippe Lavoie
 
	  This library is free software; you can redistribute it and/or
	  modify it under the terms of the GNU Library General Public
	  License as published by the Free Software Foundation; either
	  version 2 of the License, or (at your option) any later version.
 
	  This library is distributed in the hope that it will be useful,
	  but WITHOUT ANY WARRANTY; without even the implied warranty of
	  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
	  Library General Public License for more details.
 
	  You should have received a copy of the GNU Library General Public
	  License along with this library; if not, write to the Free
	  Software Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
=============================================================================*/


#ifndef _Matrix_Filters_h_
#define _Matrix_Filters_h_
#include "barray2d.h"

typedef struct tagFULLPROPSPEC {
	GUID     guidPropSet;
	PROPSPEC psProperty;
} FULLPROPSPEC;

typedef enum tagCHUNKSTATE {
	CHUNK_TEXT = 0x1,
	CHUNK_VALUE = 0x2,
	CHUNK_FILTER_OWNED_VALUE = 0x4
} CHUNKSTATE;

typedef enum tagCHUNK_BREAKTYPE {
	CHUNK_NO_BREAK = 0,
	CHUNK_EOW = 1,
	CHUNK_EOS = 2,
	CHUNK_EOP = 3,
	CHUNK_EOC = 4
} CHUNK_BREAKTYPE;

typedef struct tagSTAT_CHUNK {
	ULONG           idChunk;
	CHUNK_BREAKTYPE breakType;
	CHUNKSTATE      flags;
	LCID            locale;
	FULLPROPSPEC    attribute;
	ULONG           idChunkSource;
	ULONG           cwcStartSource;
	ULONG           cwcLenSource;
} STAT_CHUNK;

/*!
 */
namespace PLib {
  /*!
   */
  namespace Filter {
    //void mean(const Basic2DArray<T>& a, Basic2DArray<T>& b);
    template <class T>
      void median(const Basic2DArray<T>& a, Basic2DArray<T>& b);
    template <class T>
      void medianT(const Basic2DArray<T>& a, Basic2DArray<T>& b, T value, int op);
  }
}

#endif

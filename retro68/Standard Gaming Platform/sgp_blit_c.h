#ifndef SGP_BLIT_C_H
#define SGP_BLIT_C_H

/* JA2 PPC: C counterparts of the x86 inline-assembly loops in
 * vobject_blitters.c. Each blitter keeps its original prologue (pointer,
 * clipping and line-skip set-up) and replaces only its __asm block, so
 * these macros use the same control flow as the assembly, including its
 * quirks (e.g. the right-hand clip skip scans raw bytes for the 0 that
 * ends a line).
 *
 * ETRLE run bytes: bit 7 set = (n & 0x7f) transparent pixels, 0 = end of
 * line, otherwise n literal palette indices follow.
 *
 * LITERAL is a statement that may use d_ (UINT16 * destination pixel) and
 * px_ (UINT8 source index); TRANSPARENT may use d_ and n_ (run length) and
 * must not advance d_.
 */

#include "types.h"
#include <string.h>

void SGPBlitterNotPorted( const char *pName );

#define SGP_BLIT_NOT_PORTED( name ) \
	do { SGPBlitterNotPorted( name ); return( FALSE ); } while( 0 )

#define SGP_ETRLE_UNCLIPPED( pSrc, pDest, uiLines, uiLineSkip, LITERAL, TRANSPARENT ) \
	do \
	{ \
		UINT8 *s_ = (UINT8 *)( pSrc ); \
		UINT16 *d_ = (UINT16 *)( pDest ); \
		UINT32 h_ = (UINT32)( uiLines ); \
		for( ;; ) \
		{ \
			UINT32 n_ = *s_++; \
			if( n_ & 0x80 ) \
			{ \
				n_ &= 0x7f; \
				TRANSPARENT; \
				d_ += n_; \
			} \
			else if( n_ == 0 ) \
			{ \
				if( --h_ == 0 ) \
					break; \
				d_ = (UINT16 *)( (UINT8 *)d_ + ( uiLineSkip ) ); \
			} \
			else \
			{ \
				do \
				{ \
					UINT8 px_ = *s_++; \
					LITERAL; \
					d_++; \
				} while( --n_ ); \
			} \
		} \
	} while( 0 )

#define SGP_ETRLE_CLIPPED( pSrc, pDest, iTopSkip, iLeftSkip, iBlitLength, iBlitHeight, uiLineSkip, LITERAL, TRANSPARENT ) \
	do \
	{ \
		__label__ line_, setup_, dispatch_, literal_, transparent_, rightskip_; \
		UINT8 *s_ = (UINT8 *)( pSrc ); \
		UINT16 *d_ = (UINT16 *)( pDest ); \
		INT32 rows_ = (INT32)( iBlitHeight ); \
		INT32 top_ = (INT32)( iTopSkip ); \
		UINT32 count_, n_, unblitted_; \
		while( top_ > 0 ) \
		{ \
			n_ = *s_++; \
			if( n_ & 0x80 ) \
				continue; \
			if( n_ == 0 ) \
			{ \
				top_--; \
				continue; \
			} \
			s_ += n_; \
		} \
	line_: \
		unblitted_ = 0; \
		count_ = (UINT32)( iLeftSkip ); \
		while( count_ != 0 ) \
		{ \
			n_ = *s_++; \
			if( n_ & 0x80 ) \
			{ \
				n_ &= 0x7f; \
				if( n_ == count_ ) \
					goto setup_; \
				if( n_ < count_ ) \
				{ \
					count_ -= n_; \
					continue; \
				} \
				n_ -= count_; \
				count_ = (UINT32)( iBlitLength ); \
				unblitted_ = 0; \
				goto transparent_; \
			} \
			if( n_ == count_ ) \
			{ \
				s_ += n_; \
				goto setup_; \
			} \
			if( n_ < count_ ) \
			{ \
				s_ += n_; \
				count_ -= n_; \
				continue; \
			} \
			s_ += count_; \
			n_ -= count_; \
			count_ = (UINT32)( iBlitLength ); \
			unblitted_ = 0; \
			goto literal_; \
		} \
	setup_: \
		count_ = (UINT32)( iBlitLength ); \
		unblitted_ = 0; \
	dispatch_: \
		if( count_ == 0 ) \
			goto rightskip_; \
		n_ = *s_++; \
		if( n_ & 0x80 ) \
		{ \
			n_ &= 0x7f; \
			goto transparent_; \
		} \
	literal_: \
		if( n_ > count_ ) \
		{ \
			unblitted_ = n_ - count_; \
			n_ = count_; \
		} \
		count_ -= n_; \
		while( n_ ) \
		{ \
			UINT8 px_ = *s_++; \
			LITERAL; \
			d_++; \
			n_--; \
		} \
		s_ += unblitted_; \
		goto dispatch_; \
	transparent_: \
		if( n_ > count_ ) \
			n_ = count_; \
		count_ -= n_; \
		TRANSPARENT; \
		d_ += n_; \
		goto dispatch_; \
	rightskip_: \
		while( *s_++ != 0 ) \
		{ \
		} \
		if( --rows_ <= 0 ) \
			break; \
		d_ = (UINT16 *)( (UINT8 *)d_ + ( uiLineSkip ) ); \
		goto line_; \
	} while( 0 )

/* JA2 PPC: _Z variants walk a second UINT16 pointer z_ (the Z buffer, same
 * pitch as the destination) in step with d_, like ebx in the assembly.
 * TRANSPARENT may use z_ too and must not advance it; NEWLINE runs after
 * both pointers moved to the next line (e.g. to toggle a line parity flag).
 */

#define SGP_ETRLE_UNCLIPPED_Z( pSrc, pDest, pZ, uiLines, uiLineSkip, LITERAL, TRANSPARENT, NEWLINE ) \
	do \
	{ \
		UINT8 *s_ = (UINT8 *)( pSrc ); \
		UINT16 *d_ = (UINT16 *)( pDest ); \
		UINT16 *z_ = (UINT16 *)( pZ ); \
		UINT32 h_ = (UINT32)( uiLines ); \
		for( ;; ) \
		{ \
			UINT32 n_ = *s_++; \
			if( n_ & 0x80 ) \
			{ \
				n_ &= 0x7f; \
				TRANSPARENT; \
				d_ += n_; \
				z_ += n_; \
			} \
			else if( n_ == 0 ) \
			{ \
				if( --h_ == 0 ) \
					break; \
				d_ = (UINT16 *)( (UINT8 *)d_ + ( uiLineSkip ) ); \
				z_ = (UINT16 *)( (UINT8 *)z_ + ( uiLineSkip ) ); \
				NEWLINE; \
			} \
			else \
			{ \
				do \
				{ \
					UINT8 px_ = *s_++; \
					LITERAL; \
					d_++; \
					z_++; \
				} while( --n_ ); \
			} \
		} \
	} while( 0 )

#define SGP_ETRLE_CLIPPED_Z( pSrc, pDest, pZ, iTopSkip, iLeftSkip, iBlitLength, iBlitHeight, uiLineSkip, LITERAL, TRANSPARENT, NEWLINE ) \
	do \
	{ \
		__label__ line_, setup_, dispatch_, literal_, transparent_, rightskip_; \
		UINT8 *s_ = (UINT8 *)( pSrc ); \
		UINT16 *d_ = (UINT16 *)( pDest ); \
		UINT16 *z_ = (UINT16 *)( pZ ); \
		INT32 rows_ = (INT32)( iBlitHeight ); \
		INT32 top_ = (INT32)( iTopSkip ); \
		UINT32 count_, n_, unblitted_; \
		while( top_ > 0 ) \
		{ \
			n_ = *s_++; \
			if( n_ & 0x80 ) \
				continue; \
			if( n_ == 0 ) \
			{ \
				top_--; \
				continue; \
			} \
			s_ += n_; \
		} \
	line_: \
		unblitted_ = 0; \
		count_ = (UINT32)( iLeftSkip ); \
		while( count_ != 0 ) \
		{ \
			n_ = *s_++; \
			if( n_ & 0x80 ) \
			{ \
				n_ &= 0x7f; \
				if( n_ == count_ ) \
					goto setup_; \
				if( n_ < count_ ) \
				{ \
					count_ -= n_; \
					continue; \
				} \
				n_ -= count_; \
				count_ = (UINT32)( iBlitLength ); \
				unblitted_ = 0; \
				goto transparent_; \
			} \
			if( n_ == count_ ) \
			{ \
				s_ += n_; \
				goto setup_; \
			} \
			if( n_ < count_ ) \
			{ \
				s_ += n_; \
				count_ -= n_; \
				continue; \
			} \
			s_ += count_; \
			n_ -= count_; \
			count_ = (UINT32)( iBlitLength ); \
			unblitted_ = 0; \
			goto literal_; \
		} \
	setup_: \
		count_ = (UINT32)( iBlitLength ); \
		unblitted_ = 0; \
	dispatch_: \
		if( count_ == 0 ) \
			goto rightskip_; \
		n_ = *s_++; \
		if( n_ & 0x80 ) \
		{ \
			n_ &= 0x7f; \
			goto transparent_; \
		} \
	literal_: \
		if( n_ > count_ ) \
		{ \
			unblitted_ = n_ - count_; \
			n_ = count_; \
		} \
		count_ -= n_; \
		while( n_ ) \
		{ \
			UINT8 px_ = *s_++; \
			LITERAL; \
			d_++; \
			z_++; \
			n_--; \
		} \
		s_ += unblitted_; \
		goto dispatch_; \
	transparent_: \
		if( n_ > count_ ) \
			n_ = count_; \
		count_ -= n_; \
		TRANSPARENT; \
		d_ += n_; \
		z_ += n_; \
		goto dispatch_; \
	rightskip_: \
		while( *s_++ != 0 ) \
		{ \
		} \
		if( --rows_ <= 0 ) \
			break; \
		d_ = (UINT16 *)( (UINT8 *)d_ + ( uiLineSkip ) ); \
		z_ = (UINT16 *)( (UINT8 *)z_ + ( uiLineSkip ) ); \
		NEWLINE; \
		goto line_; \
	} while( 0 )

/* JA2 PPC: ETRLE16 = the 16-bit-pixel ETRLE of the Blt16BPPData* blitters:
 * a literal run of n is followed by n native UINT16 pixels (px_ is a
 * UINT16 here, read with memcpy as the data is unaligned), and unlike the
 * 8-bit loops the right-hand clip skip parses runs properly.
 */

#define SGP_ETRLE16_CLIPPED_Z( pSrc, pDest, pZ, iTopSkip, iLeftSkip, iBlitLength, iBlitHeight, uiLineSkip, LITERAL, TRANSPARENT, NEWLINE ) \
	do \
	{ \
		__label__ line_, setup_, dispatch_, literal_, transparent_, rightskip_; \
		UINT8 *s_ = (UINT8 *)( pSrc ); \
		UINT16 *d_ = (UINT16 *)( pDest ); \
		UINT16 *z_ = (UINT16 *)( pZ ); \
		INT32 rows_ = (INT32)( iBlitHeight ); \
		INT32 top_ = (INT32)( iTopSkip ); \
		UINT32 count_, n_, unblitted_; \
		while( top_ > 0 ) \
		{ \
			n_ = *s_++; \
			if( n_ & 0x80 ) \
				continue; \
			if( n_ == 0 ) \
			{ \
				top_--; \
				continue; \
			} \
			s_ += n_ * 2; \
		} \
	line_: \
		unblitted_ = 0; \
		count_ = (UINT32)( iLeftSkip ); \
		while( count_ != 0 ) \
		{ \
			n_ = *s_++; \
			if( n_ & 0x80 ) \
			{ \
				n_ &= 0x7f; \
				if( n_ == count_ ) \
					goto setup_; \
				if( n_ < count_ ) \
				{ \
					count_ -= n_; \
					continue; \
				} \
				n_ -= count_; \
				count_ = (UINT32)( iBlitLength ); \
				unblitted_ = 0; \
				goto transparent_; \
			} \
			if( n_ == count_ ) \
			{ \
				s_ += n_ * 2; \
				goto setup_; \
			} \
			if( n_ < count_ ) \
			{ \
				s_ += n_ * 2; \
				count_ -= n_; \
				continue; \
			} \
			s_ += count_ * 2; \
			n_ -= count_; \
			count_ = (UINT32)( iBlitLength ); \
			unblitted_ = 0; \
			goto literal_; \
		} \
	setup_: \
		count_ = (UINT32)( iBlitLength ); \
		unblitted_ = 0; \
	dispatch_: \
		if( count_ == 0 ) \
			goto rightskip_; \
		n_ = *s_++; \
		if( n_ & 0x80 ) \
		{ \
			n_ &= 0x7f; \
			goto transparent_; \
		} \
	literal_: \
		if( n_ > count_ ) \
		{ \
			unblitted_ = n_ - count_; \
			n_ = count_; \
		} \
		count_ -= n_; \
		while( n_ ) \
		{ \
			UINT16 px_; \
			memcpy( &px_, s_, 2 ); \
			s_ += 2; \
			LITERAL; \
			d_++; \
			z_++; \
			n_--; \
		} \
		s_ += unblitted_ * 2; \
		goto dispatch_; \
	transparent_: \
		if( n_ > count_ ) \
			n_ = count_; \
		count_ -= n_; \
		TRANSPARENT; \
		d_ += n_; \
		z_ += n_; \
		goto dispatch_; \
	rightskip_: \
		for( ;; ) \
		{ \
			n_ = *s_++; \
			if( n_ & 0x80 ) \
				continue; \
			if( n_ == 0 ) \
				break; \
			s_ += n_ * 2; \
		} \
		if( --rows_ <= 0 ) \
			break; \
		d_ = (UINT16 *)( (UINT8 *)d_ + ( uiLineSkip ) ); \
		z_ = (UINT16 *)( (UINT8 *)z_ + ( uiLineSkip ) ); \
		NEWLINE; \
		goto line_; \
	} while( 0 )

/* JA2 PPC: pixelate/obscured pattern test of the assembly ("test edi, 2"):
 * a pixel is drawn when bit 1 of its destination address (the pixel column
 * parity in memory, not relative to the image) is set on lines with the
 * flag set and clear on the others.
 */
#define SGP_PIXELATE_ON( uiLineFlag ) \
	( ( ( uiLineFlag ) & 1 ) ? ( ( (UINT32)(unsigned long)d_ & 2 ) != 0 ) : ( ( (UINT32)(unsigned long)d_ & 2 ) == 0 ) )

#define SGP_FILL_RUN( value ) \
	do \
	{ \
		UINT32 k_; \
		for( k_ = 0; k_ < n_; k_++ ) \
			d_[ k_ ] = ( value ); \
	} while( 0 )

#endif

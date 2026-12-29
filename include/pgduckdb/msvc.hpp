#pragma once

#ifdef __cplusplus
// Match PostgreSQL's win32_port.h before DuckDB or the STL includes the CRT declarations.
#define stat microsoft_native_stat
#define fstat microsoft_native_fstat
#include <sys/stat.h>
#undef fstat
#undef stat

#include <intrin.h>

// PostgreSQL's generic-msvc.h passes unsigned storage to the signed 64-bit intrinsics.
inline __int64
_InterlockedCompareExchange64(volatile unsigned __int64 *ptr, __int64 value, __int64 expected) {
	return _InterlockedCompareExchange64(reinterpret_cast<volatile __int64 *>(ptr), value, expected);
}

inline __int64
_InterlockedExchange64(volatile unsigned __int64 *ptr, __int64 value) {
	return _InterlockedExchange64(reinterpret_cast<volatile __int64 *>(ptr), value);
}

inline __int64
_InterlockedExchangeAdd64(volatile unsigned __int64 *ptr, __int64 value) {
	return _InterlockedExchangeAdd64(reinterpret_cast<volatile __int64 *>(ptr), value);
}
#endif

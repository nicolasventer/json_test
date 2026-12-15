#pragma once

#include <ostream> // IWYU pragma: keep

#define ENUM_OSTREAM_CASE(name) \
	case name: return os << #name;

#define ENUM_OSTREAM_FE_1(a1)																																					  ENUM_OSTREAM_CASE(a1)
#define ENUM_OSTREAM_FE_2(a1, a2)																																				  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_1(a2)
#define ENUM_OSTREAM_FE_3(a1, a2, a3)																																			  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_2(a2, a3)
#define ENUM_OSTREAM_FE_4(a1, a2, a3, a4)																																		  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_3(a2, a3, a4)
#define ENUM_OSTREAM_FE_5(a1, a2, a3, a4, a5)																																	  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_4(a2, a3, a4, a5)
#define ENUM_OSTREAM_FE_6(a1, a2, a3, a4, a5, a6)																																  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_5(a2, a3, a4, a5, a6)
#define ENUM_OSTREAM_FE_7(a1, a2, a3, a4, a5, a6, a7)																															  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_6(a2, a3, a4, a5, a6, a7)
#define ENUM_OSTREAM_FE_8(a1, a2, a3, a4, a5, a6, a7, a8)																														  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_7(a2, a3, a4, a5, a6, a7, a8)
#define ENUM_OSTREAM_FE_9(a1, a2, a3, a4, a5, a6, a7, a8, a9)																													  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_8(a2, a3, a4, a5, a6, a7, a8, a9)
#define ENUM_OSTREAM_FE_10(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10)																												  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_9(a2, a3, a4, a5, a6, a7, a8, a9, a10)
#define ENUM_OSTREAM_FE_11(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11)																										  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_10(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11)
#define ENUM_OSTREAM_FE_12(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12)																									  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_11(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12)
#define ENUM_OSTREAM_FE_13(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13)																								  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_12(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13)
#define ENUM_OSTREAM_FE_14(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14)																							  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_13(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14)
#define ENUM_OSTREAM_FE_15(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15)																					  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_14(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15)
#define ENUM_OSTREAM_FE_16(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16)																				  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_15(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16)
#define ENUM_OSTREAM_FE_17(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17)																			  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_16(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17)
#define ENUM_OSTREAM_FE_18(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18)																		  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_17(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18)
#define ENUM_OSTREAM_FE_19(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19)																  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_18(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19)
#define ENUM_OSTREAM_FE_20(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20)															  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_19(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20)
#define ENUM_OSTREAM_FE_21(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21)														  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_20(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21)
#define ENUM_OSTREAM_FE_22(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22)													  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_21(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22)
#define ENUM_OSTREAM_FE_23(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23)											  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_22(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23)
#define ENUM_OSTREAM_FE_24(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24)										  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_23(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24)
#define ENUM_OSTREAM_FE_25(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25)									  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_24(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25)
#define ENUM_OSTREAM_FE_26(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26)								  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_25(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26)
#define ENUM_OSTREAM_FE_27(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27)						  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_26(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27)
#define ENUM_OSTREAM_FE_28(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28)					  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_27(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28)
#define ENUM_OSTREAM_FE_29(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29)				  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_28(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29)
#define ENUM_OSTREAM_FE_30(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29, a30)			  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_29(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29, a30)
#define ENUM_OSTREAM_FE_31(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29, a30, a31)	  ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_30(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29, a30, a31)
#define ENUM_OSTREAM_FE_32(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29, a30, a31, a32) ENUM_OSTREAM_CASE(a1) ENUM_OSTREAM_FE_31(a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29, a30, a31, a32)

#define ENUM_CLASS_OSTREAM_CASE(Enum, name) \
	case Enum::name: return os << #name;

#define ENUM_CLASS_OSTREAM_FE_1(Enum, a1)																																					  ENUM_CLASS_OSTREAM_CASE(Enum, a1)
#define ENUM_CLASS_OSTREAM_FE_2(Enum, a1, a2)																																				  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_1(Enum, a2)
#define ENUM_CLASS_OSTREAM_FE_3(Enum, a1, a2, a3)																																			  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_2(Enum, a2, a3)
#define ENUM_CLASS_OSTREAM_FE_4(Enum, a1, a2, a3, a4)																																		  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_3(Enum, a2, a3, a4)
#define ENUM_CLASS_OSTREAM_FE_5(Enum, a1, a2, a3, a4, a5)																																	  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_4(Enum, a2, a3, a4, a5)
#define ENUM_CLASS_OSTREAM_FE_6(Enum, a1, a2, a3, a4, a5, a6)																																  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_5(Enum, a2, a3, a4, a5, a6)
#define ENUM_CLASS_OSTREAM_FE_7(Enum, a1, a2, a3, a4, a5, a6, a7)																															  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_6(Enum, a2, a3, a4, a5, a6, a7)
#define ENUM_CLASS_OSTREAM_FE_8(Enum, a1, a2, a3, a4, a5, a6, a7, a8)																														  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_7(Enum, a2, a3, a4, a5, a6, a7, a8)
#define ENUM_CLASS_OSTREAM_FE_9(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9)																													  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_8(Enum, a2, a3, a4, a5, a6, a7, a8, a9)
#define ENUM_CLASS_OSTREAM_FE_10(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10)																												  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_9(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10)
#define ENUM_CLASS_OSTREAM_FE_11(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11)																										  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_10(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11)
#define ENUM_CLASS_OSTREAM_FE_12(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12)																									  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_11(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12)
#define ENUM_CLASS_OSTREAM_FE_13(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13)																								  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_12(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13)
#define ENUM_CLASS_OSTREAM_FE_14(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14)																							  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_13(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14)
#define ENUM_CLASS_OSTREAM_FE_15(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15)																					  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_14(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15)
#define ENUM_CLASS_OSTREAM_FE_16(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16)																				  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_15(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16)
#define ENUM_CLASS_OSTREAM_FE_17(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17)																			  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_16(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17)
#define ENUM_CLASS_OSTREAM_FE_18(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18)																		  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_17(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18)
#define ENUM_CLASS_OSTREAM_FE_19(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19)																  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_18(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19)
#define ENUM_CLASS_OSTREAM_FE_20(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20)															  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_19(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20)
#define ENUM_CLASS_OSTREAM_FE_21(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21)														  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_20(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21)
#define ENUM_CLASS_OSTREAM_FE_22(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22)													  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_21(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22)
#define ENUM_CLASS_OSTREAM_FE_23(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23)											  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_22(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23)
#define ENUM_CLASS_OSTREAM_FE_24(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24)										  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_23(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24)
#define ENUM_CLASS_OSTREAM_FE_25(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25)									  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_24(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25)
#define ENUM_CLASS_OSTREAM_FE_26(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26)								  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_25(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26)
#define ENUM_CLASS_OSTREAM_FE_27(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27)						  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_26(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27)
#define ENUM_CLASS_OSTREAM_FE_28(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28)					  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_27(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28)
#define ENUM_CLASS_OSTREAM_FE_29(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29)				  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_28(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29)
#define ENUM_CLASS_OSTREAM_FE_30(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29, a30)			  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_29(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29, a30)
#define ENUM_CLASS_OSTREAM_FE_31(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29, a30, a31)	  ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_30(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29, a30, a31)
#define ENUM_CLASS_OSTREAM_FE_32(Enum, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29, a30, a31, a32) ENUM_CLASS_OSTREAM_CASE(Enum, a1) ENUM_CLASS_OSTREAM_FE_31(Enum, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29, a30, a31, a32)

#define ENUM_OSTREAM_PICK(_1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, _12, _13, _14, _15, _16, _17, _18, _19, _20, _21, _22, _23, _24, _25, _26, _27, _28, _29, _30, _31, _32, NAME, ...) NAME
#define ENUM_OSTREAM_EXPAND(x)										 x

#define ENUM_OSTREAM(Enum, ...)                                   \
	inline std::ostream& operator<<(std::ostream& os, Enum value) \
	{                                                             \
		switch (value)                                            \
		{                                                         \
			ENUM_OSTREAM_EXPAND(ENUM_OSTREAM_PICK(__VA_ARGS__,    \
				ENUM_OSTREAM_FE_32,                               \
				ENUM_OSTREAM_FE_31,                               \
				ENUM_OSTREAM_FE_30,                               \
				ENUM_OSTREAM_FE_29,                               \
				ENUM_OSTREAM_FE_28,                               \
				ENUM_OSTREAM_FE_27,                               \
				ENUM_OSTREAM_FE_26,                               \
				ENUM_OSTREAM_FE_25,                               \
				ENUM_OSTREAM_FE_24,                               \
				ENUM_OSTREAM_FE_23,                               \
				ENUM_OSTREAM_FE_22,                               \
				ENUM_OSTREAM_FE_21,                               \
				ENUM_OSTREAM_FE_20,                               \
				ENUM_OSTREAM_FE_19,                               \
				ENUM_OSTREAM_FE_18,                               \
				ENUM_OSTREAM_FE_17,                               \
				ENUM_OSTREAM_FE_16,                               \
				ENUM_OSTREAM_FE_15,                               \
				ENUM_OSTREAM_FE_14,                               \
				ENUM_OSTREAM_FE_13,                               \
				ENUM_OSTREAM_FE_12,                               \
				ENUM_OSTREAM_FE_11,                               \
				ENUM_OSTREAM_FE_10,                               \
				ENUM_OSTREAM_FE_9,                                \
				ENUM_OSTREAM_FE_8,                                \
				ENUM_OSTREAM_FE_7,                                \
				ENUM_OSTREAM_FE_6,                                \
				ENUM_OSTREAM_FE_5,                                \
				ENUM_OSTREAM_FE_4,                                \
				ENUM_OSTREAM_FE_3,                                \
				ENUM_OSTREAM_FE_2,                                \
				ENUM_OSTREAM_FE_1)(__VA_ARGS__))                  \
		}                                                         \
		return os;                                                \
	}

#define ENUM_CLASS_OSTREAM(Enum, ...)                             \
	inline std::ostream& operator<<(std::ostream& os, Enum value) \
	{                                                             \
		switch (value)                                            \
		{                                                         \
			ENUM_OSTREAM_EXPAND(ENUM_OSTREAM_PICK(__VA_ARGS__,    \
				ENUM_CLASS_OSTREAM_FE_32,                         \
				ENUM_CLASS_OSTREAM_FE_31,                         \
				ENUM_CLASS_OSTREAM_FE_30,                         \
				ENUM_CLASS_OSTREAM_FE_29,                         \
				ENUM_CLASS_OSTREAM_FE_28,                         \
				ENUM_CLASS_OSTREAM_FE_27,                         \
				ENUM_CLASS_OSTREAM_FE_26,                         \
				ENUM_CLASS_OSTREAM_FE_25,                         \
				ENUM_CLASS_OSTREAM_FE_24,                         \
				ENUM_CLASS_OSTREAM_FE_23,                         \
				ENUM_CLASS_OSTREAM_FE_22,                         \
				ENUM_CLASS_OSTREAM_FE_21,                         \
				ENUM_CLASS_OSTREAM_FE_20,                         \
				ENUM_CLASS_OSTREAM_FE_19,                         \
				ENUM_CLASS_OSTREAM_FE_18,                         \
				ENUM_CLASS_OSTREAM_FE_17,                         \
				ENUM_CLASS_OSTREAM_FE_16,                         \
				ENUM_CLASS_OSTREAM_FE_15,                         \
				ENUM_CLASS_OSTREAM_FE_14,                         \
				ENUM_CLASS_OSTREAM_FE_13,                         \
				ENUM_CLASS_OSTREAM_FE_12,                         \
				ENUM_CLASS_OSTREAM_FE_11,                         \
				ENUM_CLASS_OSTREAM_FE_10,                         \
				ENUM_CLASS_OSTREAM_FE_9,                          \
				ENUM_CLASS_OSTREAM_FE_8,                          \
				ENUM_CLASS_OSTREAM_FE_7,                          \
				ENUM_CLASS_OSTREAM_FE_6,                          \
				ENUM_CLASS_OSTREAM_FE_5,                          \
				ENUM_CLASS_OSTREAM_FE_4,                          \
				ENUM_CLASS_OSTREAM_FE_3,                          \
				ENUM_CLASS_OSTREAM_FE_2,                          \
				ENUM_CLASS_OSTREAM_FE_1)(Enum, __VA_ARGS__))      \
		}                                                         \
		return os;                                                \
	}

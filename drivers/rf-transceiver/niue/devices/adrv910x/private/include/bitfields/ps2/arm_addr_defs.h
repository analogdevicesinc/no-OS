/* SPDX-License-Identifier: LicenseRef-ADI-ADRV910X-SLA */
#ifndef _ARM_ADDR_DEFS
#define _ARM_ADDR_DEFS 1

#define ARM_INT_CTL_TYPE_ADDR	0xE000E004 // arm Interrupt Controller Type Register
#define ARM_AUX_CTL_ADDR	0xE000E008 // arm Auxiliary Control Register

#define ARM_SYSTICK_CTL_ADDR	0xE000E010 // arm SYSTICK Control and Status Register
#define ARM_SYSTICK_RELV_ADDR	0xE000E014 // arm SYSTICK Reload Value Register
#define ARM_SYSTICK_CURV_ADDR	0xE000E018 // arm SYSTICK Current Value Register
#define ARM_SYSTICK_CALV_ADDR	0xE000E01C // arm SYSTICK Calibration Value Register

#define ARM_SETENA0_ADDR	0xE000E100 // arm External Interrupt SETEN0 Register [31:0]
#define ARM_SETENA1_ADDR	0xE000E104 // arm External Interrupt SETEN1 Register [63:32]
#define ARM_SETENA2_ADDR	0xE000E108 // arm External Interrupt SETEN2 Register [95:64]
#define ARM_SETENA3_ADDR	0xE000E10C // arm External Interrupt SETEN3 Register [127:96]
#define ARM_SETENA4_ADDR	0xE000E110 // arm External Interrupt SETEN4 Register [159:128]
#define ARM_SETENA5_ADDR	0xE000E114 // arm External Interrupt SETEN5 Register [191:160]
#define ARM_SETENA6_ADDR	0xE000E118 // arm External Interrupt SETEN6 Register [223:192]
#define ARM_SETENA7_ADDR	0xE000E11C // arm External Interrupt SETEN7 Register [255:224]

#define ARM_CLRENA0_ADDR	0xE000E180 // arm External Interrupt CLREN0 Register [31:0]
#define ARM_CLRENA1_ADDR	0xE000E184 // arm External Interrupt CLREN1 Register [63:32]
#define ARM_CLRENA2_ADDR	0xE000E188 // arm External Interrupt CLREN2 Register [95:64]
#define ARM_CLRENA3_ADDR	0xE000E18C // arm External Interrupt CLREN3 Register [127:96]
#define ARM_CLRENA4_ADDR	0xE000E190 // arm External Interrupt CLREN4 Register [159:128]
#define ARM_CLRENA5_ADDR	0xE000E194 // arm External Interrupt CLREN5 Register [191:160]
#define ARM_CLRENA6_ADDR	0xE000E198 // arm External Interrupt CLREN6 Register [223:192]
#define ARM_CLRENA7_ADDR	0xE000E19C // arm External Interrupt CLREN7 Register [255:224]

#define ARM_SETPEND0_ADDR	0xE000E200 // arm External Interrupt SETPEND0 Register [31:0]
#define ARM_SETPEND1_ADDR	0xE000E204 // arm External Interrupt SETPEND1 Register [63:32]
#define ARM_SETPEND2_ADDR	0xE000E208 // arm External Interrupt SETPEND2 Register [95:64]
#define ARM_SETPEND3_ADDR	0xE000E20C // arm External Interrupt SETPEND3 Register [127:96]
#define ARM_SETPEND4_ADDR	0xE000E210 // arm External Interrupt SETPEND4 Register [159:128]
#define ARM_SETPEND5_ADDR	0xE000E214 // arm External Interrupt SETPEND5 Register [191:160]
#define ARM_SETPEND6_ADDR	0xE000E218 // arm External Interrupt SETPEND6 Register [223:192]
#define ARM_SETPEND7_ADDR	0xE000E21C // arm External Interrupt SETPEND7 Register [255:224]

#define ARM_CLRPEND0_ADDR	0xE000E280 // arm External Interrupt CLRPEND0 Register [31:0]
#define ARM_CLRPEND1_ADDR	0xE000E284 // arm External Interrupt CLRPEND1 Register [63:32]
#define ARM_CLRPEND2_ADDR	0xE000E288 // arm External Interrupt CLRPEND2 Register [95:64]
#define ARM_CLRPEND3_ADDR	0xE000E28C // arm External Interrupt CLRPEND3 Register [127:96]
#define ARM_CLRPEND4_ADDR	0xE000E290 // arm External Interrupt CLRPEND4 Register [159:128]
#define ARM_CLRPEND5_ADDR	0xE000E294 // arm External Interrupt CLRPEND5 Register [191:160]
#define ARM_CLRPEND6_ADDR	0xE000E298 // arm External Interrupt CLRPEND6 Register [223:192]
#define ARM_CLRPEND7_ADDR	0xE000E29C // arm External Interrupt CLRPEND7 Register [255:224]

#define ARM_ACTIVE0_ADDR	0xE000E300 // arm External Interrupt ACTIVE0 Register [31:0]
#define ARM_ACTIVE1_ADDR	0xE000E304 // arm External Interrupt ACTIVE1 Register [63:32]
#define ARM_ACTIVE2_ADDR	0xE000E308 // arm External Interrupt ACTIVE2 Register [95:64]
#define ARM_ACTIVE3_ADDR	0xE000E30C // arm External Interrupt ACTIVE3 Register [127:96]
#define ARM_ACTIVE4_ADDR	0xE000E310 // arm External Interrupt ACTIVE4 Register [159:128]
#define ARM_ACTIVE5_ADDR	0xE000E314 // arm External Interrupt ACTIVE5 Register [191:160]
#define ARM_ACTIVE6_ADDR	0xE000E318 // arm External Interrupt ACTIVE6 Register [223:192]
#define ARM_ACTIVE7_ADDR	0xE000E31C // arm External Interrupt ACTIVE7 Register [255:224]

#define ARM_PRI0_ADDR		0xE000E400 // arm External Interrupt Priority0  Level Register
#define ARM_PRI1_ADDR		0xE000E401 // arm External Interrupt Priority1  Level Register
#define ARM_PRI2_ADDR		0xE000E402 // arm External Interrupt Priority2  Level Register
#define ARM_PRI3_ADDR		0xE000E403 // arm External Interrupt Priority3  Level Register
#define ARM_PRI4_ADDR		0xE000E404 // arm External Interrupt Priority4  Level Register
#define ARM_PRI5_ADDR		0xE000E405 // arm External Interrupt Priority5  Level Register
#define ARM_PRI6_ADDR		0xE000E406 // arm External Interrupt Priority6  Level Register
#define ARM_PRI7_ADDR		0xE000E407 // arm External Interrupt Priority7  Level Register
#define ARM_PRI8_ADDR		0xE000E408 // arm External Interrupt Priority8  Level Register
#define ARM_PRI9_ADDR		0xE000E409 // arm External Interrupt Priority9  Level Register
#define ARM_PRI10_ADDR		0xE000E40A // arm External Interrupt Priority10 Level Register
#define ARM_PRI11_ADDR		0xE000E40B // arm External Interrupt Priority11 Level Register
#define ARM_PRI12_ADDR		0xE000E40C // arm External Interrupt Priority12 Level Register
#define ARM_PRI13_ADDR		0xE000E40D // arm External Interrupt Priority13 Level Register
#define ARM_PRI14_ADDR		0xE000E40E // arm External Interrupt Priority14 Level Register
#define ARM_PRI15_ADDR		0xE000E40F // arm External Interrupt Priority15 Level Register
#define ARM_PRI16_ADDR		0xE000E410 // arm External Interrupt Priority16 Level Register
#define ARM_PRI17_ADDR		0xE000E411 // arm External Interrupt Priority17 Level Register
#define ARM_PRI18_ADDR		0xE000E412 // arm External Interrupt Priority18 Level Register
#define ARM_PRI19_ADDR		0xE000E413 // arm External Interrupt Priority19 Level Register
#define ARM_PRI20_ADDR		0xE000E414 // arm External Interrupt Priority20 Level Register
#define ARM_PRI21_ADDR		0xE000E415 // arm External Interrupt Priority21 Level Register
#define ARM_PRI22_ADDR		0xE000E416 // arm External Interrupt Priority22 Level Register
#define ARM_PRI23_ADDR		0xE000E417 // arm External Interrupt Priority23 Level Register
#define ARM_PRI24_ADDR		0xE000E418 // arm External Interrupt Priority24 Level Register
#define ARM_PRI25_ADDR		0xE000E419 // arm External Interrupt Priority25 Level Register
#define ARM_PRI26_ADDR		0xE000E41A // arm External Interrupt Priority26 Level Register
#define ARM_PRI27_ADDR		0xE000E41B // arm External Interrupt Priority27 Level Register
#define ARM_PRI28_ADDR		0xE000E41C // arm External Interrupt Priority28 Level Register
#define ARM_PRI29_ADDR		0xE000E41D // arm External Interrupt Priority29 Level Register
#define ARM_PRI30_ADDR		0xE000E41E // arm External Interrupt Priority30 Level Register
#define ARM_PRI31_ADDR		0xE000E41F // arm External Interrupt Priority31 Level Register
#define ARM_PRI32_ADDR		0xE000E420 // arm External Interrupt Priority32 Level Register
#define ARM_PRI33_ADDR		0xE000E421 // arm External Interrupt Priority33 Level Register
#define ARM_PRI34_ADDR		0xE000E422 // arm External Interrupt Priority34 Level Register
#define ARM_PRI35_ADDR		0xE000E423 // arm External Interrupt Priority35 Level Register
#define ARM_PRI36_ADDR		0xE000E424 // arm External Interrupt Priority36 Level Register
#define ARM_PRI37_ADDR		0xE000E425 // arm External Interrupt Priority37 Level Register
#define ARM_PRI38_ADDR		0xE000E426 // arm External Interrupt Priority38 Level Register
#define ARM_PRI39_ADDR		0xE000E427 // arm External Interrupt Priority39 Level Register
#define ARM_PRI40_ADDR		0xE000E428 // arm External Interrupt Priority40 Level Register
#define ARM_PRI41_ADDR		0xE000E429 // arm External Interrupt Priority41 Level Register
#define ARM_PRI42_ADDR		0xE000E42A // arm External Interrupt Priority42 Level Register
#define ARM_PRI43_ADDR		0xE000E42B // arm External Interrupt Priority43 Level Register
#define ARM_PRI44_ADDR		0xE000E42C // arm External Interrupt Priority44 Level Register
#define ARM_PRI45_ADDR		0xE000E42D // arm External Interrupt Priority45 Level Register
#define ARM_PRI46_ADDR		0xE000E42E // arm External Interrupt Priority46 Level Register
#define ARM_PRI47_ADDR		0xE000E42F // arm External Interrupt Priority47 Level Register
#define ARM_PRI48_ADDR		0xE000E430 // arm External Interrupt Priority48 Level Register
#define ARM_PRI49_ADDR		0xE000E431 // arm External Interrupt Priority49 Level Register
#define ARM_PRI50_ADDR		0xE000E432 // arm External Interrupt Priority50 Level Register
#define ARM_PRI51_ADDR		0xE000E433 // arm External Interrupt Priority51 Level Register
#define ARM_PRI52_ADDR		0xE000E434 // arm External Interrupt Priority52 Level Register
#define ARM_PRI53_ADDR		0xE000E435 // arm External Interrupt Priority53 Level Register
#define ARM_PRI54_ADDR		0xE000E436 // arm External Interrupt Priority54 Level Register
#define ARM_PRI55_ADDR		0xE000E437 // arm External Interrupt Priority55 Level Register
#define ARM_PRI56_ADDR		0xE000E438 // arm External Interrupt Priority56 Level Register
#define ARM_PRI57_ADDR		0xE000E439 // arm External Interrupt Priority57 Level Register
#define ARM_PRI58_ADDR		0xE000E43A // arm External Interrupt Priority58 Level Register
#define ARM_PRI59_ADDR		0xE000E43B // arm External Interrupt Priority59 Level Register
#define ARM_PRI60_ADDR		0xE000E43C // arm External Interrupt Priority60 Level Register
#define ARM_PRI61_ADDR		0xE000E43D // arm External Interrupt Priority61 Level Register
#define ARM_PRI62_ADDR		0xE000E43E // arm External Interrupt Priority62 Level Register
#define ARM_PRI63_ADDR		0xE000E43F // arm External Interrupt Priority63 Level Register
//                        ...   0XE000E4EF

#define ARM_CPUID_BASE_ADDR	0xE000ED00 // arm CPU ID BASE Register
#define ARM_ICTL_ADDR		0xE000ED04 // arm Interrupt Control and State Register
#define ARM_VTOR_ADDR		0xE000ED08 // arm Vector Table Offset Register
#define ARM_AIRC_ADDR		0xE000ED0C // arm Application Interrupt and Reset Control Register
#define ARM_SYSCTL_ADDR		0xE000ED10 // arm System Control Register
#define ARM_CFGCTL_ADDR		0xE000ED14 // arm Configuration Control Register

#define ARM_EPRI4_ADDR		0xE000ED18 // arm System Exceptions Priority Level Register Memory Management
#define ARM_EPRI5_ADDR		0xE000ED19 // arm System Exceptions Priority Level Register Bus Fault
#define ARM_EPRI6_ADDR		0xE000ED1A // arm System Exceptions Priority Level Register Usage Fault
#define ARM_EPRI7_ADDR		0xE000ED1B // arm System Exceptions Priority Level Register
#define ARM_EPRI8_ADDR		0xE000ED1C // arm System Exceptions Priority Level Register
#define ARM_EPRI9_ADDR		0xE000ED1D // arm System Exceptions Priority Level Register
#define ARM_EPRI10_ADDR		0xE000ED1E // arm System Exceptions Priority Level Register
#define ARM_EPRI11_ADDR		0xE000ED1F // arm System Exceptions Priority Level Register SVC
#define ARM_EPRI12_ADDR		0xE000ED20 // arm System Exceptions Priority Level Register Debug Mon
#define ARM_EPRI13_ADDR		0xE000ED21 // arm System Exceptions Priority Level Register
#define ARM_EPRI14_ADDR		0xE000ED22 // arm System Exceptions Priority Level Register PendSv
#define ARM_EPRI15_ADDR		0xE000ED23 // arm System Exceptions Priority Level Register SYSTICK

#define ARM_SYSHCSR_ADDR	0xE000ED24 // arm System Handler Control and State Register
#define ARM_MEMFLT_ADDR		0xE000ED28 // arm Memory Management Fault Status Register
#define ARM_BUSFLT_ADDR		0xE000ED29 // arm Bus Fault Status Register
#define ARM_USGFLT_ADDR		0xE000ED2A // arm Usage Fault Status Register
#define ARM_HRDFLT_ADDR		0xE000ED2C // arm Hard Fault Status Register
#define ARM_DBGFLT_ADDR		0xE000ED30 // arm Debug Fault Status Register
#define ARM_MMAR_ADDR		0xE000ED34 // arm Memory Manage Address Register MMAR
#define ARM_BFAR_ADDR		0xE000ED38 // arm Bus Fault Manage Address Register BFAR
#define ARM_AUXFLT_ADDR		0xE000ED3C // arm Auxiliary Fault Status Register

#define ARM_CPACR_ADDR          0xE000ED88 // arm Coprocessor Access Control Register

#define ARM_MPUT_ADDR		0xE000ED90 // arm MPU Type Register
#define ARM_MPUC_ADDR		0xE000ED94 // arm MPU Control Register
#define ARM_MPUR_ADDR		0xE000ED98 // arm MPU Region Number Register
#define ARM_MPUB_ADDR		0xE000ED9C // arm MPU Base Address Register
#define ARM_MPUBAS_ADDR		0xE000EDA0 // arm MPU Base Attribute and Size Register
#define ARM_MPUALS1B_ADDR	0xE000EDA4 // arm MPU Base Alias 1 Region Address Register 
#define ARM_MPUALS1S_ADDR	0xE000EDA8 // arm MPU Base Alias 1 Region Attribute and Size Register 
#define ARM_MPUALS2B_ADDR	0xE000EDAC // arm MPU Base Alias 2 Region Address Register 
#define ARM_MPUALS2S_ADDR	0xE000EDB0 // arm MPU Base Alias 2 Region Attribute and Size Register 
#define ARM_MPUALS3B_ADDR	0xE000EDB4 // arm MPU Base Alias 3 Region Address Register 
#define ARM_MPUALS3S_ADDR	0xE000EDB8 // arm MPU Base Alias 3 Region Attribute and Size Register 

#define ARM_DBGH_ADDR		0xE000EDF0 // arm Debug Halting Control and Status Register 
#define ARM_DBGC_ADDR		0xE000EDF4 // arm Debug Core Register Selector Register
#define ARM_DBGD_ADDR		0xE000EDF8 // arm Debug Core Register Data Register
#define ARM_DBGX_ADDR		0xE000EDFC // arm Debug Exception and Monitor Control Register

#define ARM_SFTI_ADDR		0xE000EF00 // arm Software Trigger Interrupt Register

#define ARM_NVIC_PID4_ADDR	0xE000EFD0 // arm NVIC Perpheral ID Register
#define ARM_NVIC_PID5_ADDR	0xE000EFD4 // arm NVIC Perpheral ID Register
#define ARM_NVIC_PID6_ADDR	0xE000EFD8 // arm NVIC Perpheral ID Register
#define ARM_NVIC_PID7_ADDR	0xE000EFDC // arm NVIC Perpheral ID Register
#define ARM_NVIC_PID0_ADDR	0xE000EFE0 // arm NVIC Perpheral ID Register
#define ARM_NVIC_PID1_ADDR	0xE000EFE4 // arm NVIC Perpheral ID Register
#define ARM_NVIC_PID2_ADDR	0xE000EFE8 // arm NVIC Perpheral ID Register
#define ARM_NVIC_PID3_ADDR	0xE000EFEC // arm NVIC Perpheral ID Register
#define ARM_NVIC_CID0_ADDR	0xE000EFF0 // arm NVIC Perpheral ID Register
#define ARM_NVIC_CID1_ADDR	0xE000EFF4 // arm NVIC Perpheral ID Register
#define ARM_NVIC_CID2_ADDR	0xE000EFF8 // arm NVIC Perpheral ID Register
#define ARM_NVIC_CID3_ADDR	0xE000EFFC // arm NVIC Perpheral ID Register

#endif

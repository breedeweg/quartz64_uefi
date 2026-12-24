/** @file
 *
 *  Copyright (c) 2021, Jared McNeill <jmcneill@invisible.ca>
 *
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 **/

#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/PcdLib.h>
#include <Library/TimerLib.h>
#include <Library/UefiBootServicesTableLib.h>

#include <IndustryStandard/Rk356x.h>

/* SYS_GRF */
#define GRF_TSADC_CON               (SYS_GRF + 0x0600)
#define  TSADC_ANA_REG(n)           (1U << (n))
#define  TSADC_TSEN                 BIT8

/* TS-ADC */
#define TSADC_USER_CON              (TSADC_BASE + 0x0000)
#define  INTER_PD_SOC_SHIFT         6
#define TSADC_AUTO_CON              (TSADC_BASE + 0x0004)
#define  AUTO_EN                    BIT0
#define  TSADC_Q_SEL                BIT1
#define  SRC0_EN                    BIT4
#define  SRC1_EN                    BIT5
#define TSADC_INT_EN                (TSADC_BASE + 0x0008)
#define  SHUT_2CRU_SRC_EN(n)        (1U << (8 + (n)))
#define  SHUT_2GPIO_SRC_EN(n)       (1U << (4 + (n)))
#define TSADC_COMP_SHUT(n)          (TSADC_BASE + 0x0040 + (n) * 4)
#define TSADC_HIGHT_INT_DEBOUNCE    (TSADC_BASE + 0x0060)
#define TSADC_HIGHT_TSHUT_DEBOUNCE  (TSADC_BASE + 0x0064)
#define TSADC_AUTO_PERIOD           (TSADC_BASE + 0x0068)
#define TSADC_AUTO_PERIOD_HT        (TSADC_BASE + 0x006C)

#define TSADC_CHANNELS              2       /* CPU, GPU */

/*
 * ADC codes from 80 to 125 degrees C in 5 degree steps (the RK3568 table, as in
 * AcpiTables/Tsadc.asl and Linux's rockchip_thermal.c; the code rises with the
 * temperature).
 */
STATIC CONST UINT16 mShutdownCode[] = {
  2400, 2436, 2468, 2500, 2536, 2572, 2604, 2636, 2672, 2704
};

/*
 * The hardware shutdown, as Linux's rockchip_thermal sets it (rk_tsadcv2_tshut_mode
 * in CRU mode, rk_tsadcv2_tshut_temp): the threshold in COMP_SHUT, the CRU as the
 * target in INT_EN. SRC0_EN/SRC1_EN in AUTO_CON make the shutdown valid; the caller
 * sets them, and AUTO_EN after this.
 */
STATIC
VOID
TsadcSetShutdown (
  VOID
  )
{
  UINT32 Temp;
  UINT32 Code;
  UINT32 Index;

  Temp = FixedPcdGet32 (PcdTsadcShutdownTemp);
  if (Temp == 0) {
    return;
  }
  if (Temp < 80 || Temp > 125 || (Temp % 5) != 0) {
    DEBUG ((DEBUG_ERROR, "TSADC: shutdown temperature %u C not supported\n", Temp));
    return;
  }
  Code = mShutdownCode[(Temp - 80) / 5];
  for (Index = 0; Index < TSADC_CHANNELS; Index++) {
    MmioWrite32 (TSADC_COMP_SHUT (Index), Code);
    MmioAndThenOr32 (TSADC_INT_EN, ~SHUT_2GPIO_SRC_EN (Index), SHUT_2CRU_SRC_EN (Index));
  }
  DEBUG ((DEBUG_INFO, "TSADC: hardware shutdown at %u C (code %u)\n", Temp, Code));
}

EFI_STATUS
EFIAPI
InitializeTsadc (
    IN EFI_HANDLE            ImageHandle,
    IN EFI_SYSTEM_TABLE      *SystemTable
    )
{
    UINT32 Index;

    MmioWrite32 (TSADC_USER_CON, 0x3F << INTER_PD_SOC_SHIFT);
    MmioWrite32 (TSADC_AUTO_PERIOD, 1622);
    MmioWrite32 (TSADC_AUTO_PERIOD_HT, 1622);
    MmioWrite32 (TSADC_HIGHT_INT_DEBOUNCE, 4);
    MmioWrite32 (TSADC_HIGHT_TSHUT_DEBOUNCE, 4);
    MmioWrite32 (TSADC_AUTO_CON, SRC0_EN | SRC1_EN);

    MmioWrite32 (GRF_TSADC_CON, (TSADC_TSEN << 16) | TSADC_TSEN);
    MicroSecondDelay (100);
    for (Index = 0; Index <= 2; Index++) {
        MmioWrite32 (GRF_TSADC_CON, (TSADC_ANA_REG (Index) << 16) | TSADC_ANA_REG (Index));
    }
    MicroSecondDelay (200);

    TsadcSetShutdown ();

    MmioOr32 (TSADC_AUTO_CON, AUTO_EN | TSADC_Q_SEL);
    MicroSecondDelay (100);

    return EFI_SUCCESS;
}
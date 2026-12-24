/** @file
*  GMAC devices.
*
*  Copyright (c) 2022, Jared McNeill <jmcneill@invisible.ca>
*
*  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <IndustryStandard/Acpi60.h>

// Gigabit Media Access Controller (GMAC0)
Device (MAC0) {
    Name (_HID, "PRP0001")
    Name (_UID, 2)
    Name (_CCA, Zero)
    Name (_STA, FixedPcdGet8(PcdMac0Status))

    Name (_DSD, Package () {
        ToUUID("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
        Package () {
            Package () { "compatible", Package () { "snps,dwc-qos-ethernet-4.10", "snps,dwmac-4.20a", "snps,dwmac" } },
            Package () { "interrupt-names", Package () { "macirq", "eth_wake_irq", "eth_lpi", "rx-queue-0", "tx-queue-0" } },
            Package () { "snps,mixed-burst", 1 },
            Package () { "snps,tso", 1 },
            Package () { "snps,axi-config", "AXIC" },
            Package () { "phy-mode", "rgmii" },
        }
    })

    Method (_CRS, 0x0, Serialized) {
        Name (RBUF, ResourceTemplate() {
            Memory32Fixed (ReadWrite, 0xFE2A0000, 0x10000)
            Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive) { 59, 56, 55, 57, 58 }
        })
        Return (RBUF)
    }

    Name (AXIC, Package () {
        ToUUID("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
        Package () {
            Package () { "snps,wr_osr_lmt", 4 },
            Package () { "snps,rd_osr_lmt", 8 },
            Package () { "snps,blen", Package () { 0, 0, 0, 0, 16, 8, 4 } },
        }
    })
}

// Gigabit Media Access Controller (GMAC1)
Device (MAC1) {
    Name (_HID, "PRP0001")
    Name (_UID, 3)
    Name (_CCA, Zero)
    Name (_STA, FixedPcdGet8(PcdMac1Status))

    Name (_DSD, Package () {
        ToUUID("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
        Package () {
            Package () { "compatible", Package () { "snps,dwc-qos-ethernet-4.10", "snps,dwmac-4.20a", "snps,dwmac" } },
            Package () { "interrupt-names", Package () { "macirq", "eth_wake_irq", "eth_lpi", "rx-queue-0", "tx-queue-0" } },
            Package () { "snps,mixed-burst", 1 },
            Package () { "snps,tso", 1 },
            Package () { "snps,axi-config", "AXIC" },
            Package () { "phy-mode", "rgmii" },
        }
    })

    Method (_CRS, 0x0, Serialized) {
        Name (RBUF, ResourceTemplate() {
            Memory32Fixed (ReadWrite, 0xFE010000, 0x10000)
            Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive) { 64, 61, 60, 62, 63 }
        })
        Return (RBUF)
    }

    //
    // The RGMII transmit clock follows the link speed: 125 MHz for 1000 Mb/s,
    // 25 MHz for 100, 2.5 MHz for 10. It is the CRU's clk_gmac1_rgmii_speed
    // mux, CRU_CLKSEL_CON(33) bits [5:4] (0: clk_gmac1, 2: /50, 3: /5;
    // write-masked in bits [21:20]). The firmware sets 125 MHz; an OS calls
    // function 1 with the speed in Mb/s when the link comes up, and gets the
    // speed set back, or 0 for one it can't.
    //
    OperationRegion (CRU, SystemMemory, 0xFDD20184, 0x4)
    Field (CRU, DWordAcc, NoLock, Preserve) {
        CS33,   32
    }

    Method (_DSM, 4) {
        If (LEqual (Arg0, ToUUID("7cc87364-ab34-45f2-83cf-292f9fa811bf"))) {
            Switch (ToInteger (Arg2)) {
                Case (0) {
                    Return (Buffer () { 0x3 })
                }
                Case (1) {
                    Local0 = DerefOf (Arg3 [0])
                    If (Local0 == 1000) {
                        CS33 = 0x00300000
                        Return (1000)
                    }
                    If (Local0 == 100) {
                        CS33 = 0x00300030
                        Return (100)
                    }
                    If (Local0 == 10) {
                        CS33 = 0x00300020
                        Return (10)
                    }
                    Return (0)
                }
            }
        }
        Return (Buffer () { 0x0 })
    }

    Name (AXIC, Package () {
        ToUUID("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
        Package () {
            Package () { "snps,wr_osr_lmt", 4 },
            Package () { "snps,rd_osr_lmt", 8 },
            Package () { "snps,blen", Package () { 0, 0, 0, 0, 16, 8, 4 } },
        }
    })
}

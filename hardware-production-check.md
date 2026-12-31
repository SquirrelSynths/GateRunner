# SquirrelSynths — Hardware Production Check
## Simplest physical Eurorack module, with absolutely no soldering by the maker

**Date checked:** 31 December 2026  
**Maker constraints assumed:** one-person shop in Louisiana, seated pace, no soldering at all — especially no tiny SMD work — and no mains wiring.  
**Candidates:** GateRunner 8-step gate sequencer, a utility mixer, or a clock divider.  
**Status:** research and cost model only. Nothing has been ordered, quoted with final Gerbers, or certified. Prices and tariffs move; get a live quote before committing money.

---

## Bottom line up front

**Yes, this is producible without you soldering anything — but only if the board is designed from day one around the assembler's parts library.**

The winning route for a first run is:

1. **JLCPCB Economic PCBA** for a single-sided, all-SMD board (or SMD plus a small number of through-hole parts that JLCPCB itself wave/hand-solders), using parts stocked in the JLCPCB/LCSC library.
2. **A PCB front panel** (black FR-4, or aluminium-core PCB) ordered in the same shipment — graphics in silkscreen/solder-mask, holes already drilled.
3. **Your seated work is only:** flash firmware by USB (GateRunner only), slip the panel over the already-soldered jacks/pots, tighten jack nuts with a nut driver, push knobs on, fit two standoff screws, plug it into a test rack, run a 1–2 minute check, pack it.
4. **First order: 10 units as a paid prototype/pilot**, not 50. Prove panel alignment, nut torque, flashing and testing on those 10. Then 50 for the first saleable batch.

**Simplest module to manufacture:** a **CMOS clock divider** (no firmware, no pots, easy go/no-go test), closely followed by a **4-channel utility mixer** (no firmware, but 4 pots to align and audio to listen to). **GateRunner is still very doable** and is the only one with real brand identity — it adds an MCU, 8 buttons, 8 LEDs, firmware flashing, and FCC digital-device paperwork. A sensible path is a 10-unit divider or mixer pilot to learn the factory process, then GateRunner as the flagship. If only one module ever gets made, make GateRunner — a commodity mixer/divider competes head-on with Doepfer at $87–$127 (see comparables below).

**Indicative landed cost per finished, boxed module** (details and assumptions in §6; excludes your labour, design time, FCC testing, platform/payment fees, returns):

| Module | Qty 10 | Qty 50 | Qty 100 | Plausible direct retail |
|---|---:|---:|---:|---:|
| GateRunner 8-step (RP2040) | $30–38 | $21–27 | $17–23 | $129–149 |
| 4-ch utility mixer (analog) | $22–30 | $15–21 | $12–18 | $89–119 |
| Clock divider (CMOS, no MCU) | $20–28 | $14–20 | $11–17 | $89–119 |

US assembly (MacroFab, Screaming Circuits) removes tariff/shipping uncertainty and is excellent for prototypes, but at these retail prices it roughly **doubles to triples** per-unit cost and would eat the margin on a utility module. Keep it as a fallback/quote-check, not the main plan.

The two things most likely to bite are **not** soldering:

- **Panel alignment:** the factory solders jacks/pots without your panel fitted. If hole positions/tolerances stack up wrong, the panel won't slip on. Mitigate with oversize panel holes, locating features, standoffs, and a 10-unit pilot.
- **US tariffs on China PCBA:** JLCPCB's own tariff FAQ puts PCB/SMT advance tariff collection around **35%** at the last update found, on top of freight. That is already included in the ranges above, but it is the single biggest swing factor — re-check at quote time.

---

## 1. The no-solder design rule (read this first)

Most DIY Eurorack designs follow this pattern: factory solders the SMD parts, **you** hand-solder the through-hole jacks, pots, switches, LEDs and power header with the panel fitted as an alignment jig. That pattern is explicitly out for you. Examples of that normal-but-not-for-you flow are documented by Bread Modular, whose modules have JLCPCB assemble SMD while the builder sources and hand-solders PJ301M-12 jacks, RV09 pots and headers, then flashes firmware: https://www.breadmodular.com/blog/diy-assembly-guide

So the design rules for SquirrelSynths hardware are:

| Rule | Why |
|---|---|
| Every electrical part must be in the assembler's library (JLCPCB/LCSC) **or** consigned by you in quantity — prefer library | Consigning means buying, labelling and shipping parts to China, plus customs and spares; it destroys the simplicity |
| Prefer **SMD jacks and SMD pots** (e.g. PJ301CM-type SMD jack; Bourns PTV09 / Alps RK09 SMD pots) over classic through-hole Thonkiconn/Alpha parts | SMD panel parts go through the same reflow as everything else; no wave/hand step, no alignment jig needed at the factory |
| If through-hole is unavoidable, use only parts JLCPCB marks for wave/manual assembly | JLCPCB offers wave soldering for through-hole connectors and hand soldering at a per-order labour fee plus per-joint charge (see §2) |
| Single-sided assembly, 2-layer board, 0805 passives minimum size | Keeps you in cheap Economic PCBA; 0402 is fine for the factory but makes visual inspection/rework-by-someone-else harder |
| Panel holes oversized by ~0.3–0.5 mm over jack bushings/pot shafts; two PCB standoffs carry panel load, not solder joints alone | Absorbs factory placement tolerance; stops cracked joints when customers yank patch cables |
| USB-C on the board (rear or panel edge) for RP2040 flashing; BOOTSEL + RESET buttons reachable | Firmware load becomes a seated, cable-only job; also enables customer updates |
| Shrouded, keyed 2×5 power header; reverse-polarity protection; "-12V" silkscreened big | The commonest field fault is a ribbon fitted backwards (see §8) |

One encouraging data point: an SMD Eurorack jack (HOAUC PJ301CM) exists as a stocked JLCPCB extended part at roughly $0.24–$0.34 depending on quantity, and JLCPCB solders it with the board — exactly the class of part this design needs, though stock must be re-checked and bought into the parts library before ordering: https://tzdm.zudolab.dev/docs/project/hand-parts/

---

## 2. PCB assembly services compared

### 2.1 JLCPCB PCBA (China) — recommended main route

- **Minimums:** Economic PCBA 2–50 boards; Standard PCBA 2–80,000. SMT, through-hole and mixed assembly supported.
- **Published assembly pricing:** Economic setup **$8.18**, stencil **$1.53**, SMT **$0.0016 per solder joint**; Standard setup $25.56 single-sided / $51.12 double-sided, stencil $8.21/$16.42. Hand-soldering labour about **$3.50–$3.58 per order** plus manual-assembly per-joint charges (~$0.0164/joint). Extended (non-basic) parts attract a feeder-loading fee of about **$3.07 per unique part number** on Economic — this is per part *type*, not per board, so it hurts at qty 10 and fades by qty 50–100.
- **Lead time:** bare-board fabrication ~2–3 days for 2-layer, then assembly mostly within 24–48 hours; JLCPCB advertises assembled prototypes ready to ship in as little as 4–5 days. Realistic door-to-Louisiana: **about 1.5–3 weeks** including freight and customs, longer if a part is out of stock (global sourcing can add 9–15 days).
- **Parts:** 760,000+ in-stock library parts claimed; every part needs an LCSC number in the BOM. Basic parts carry no feeder fee; extended parts do. Consigned parts are accepted, but see §1 — avoid.
- **Through-hole:** wave soldering available for eligible through-hole parts (adds ~1 day); manual/hand soldering priced per joint as above.
- **Freight/tariffs to the US:** default UPS Express Saver DDP (duties prepaid, nothing collected at the door), roughly $26 for a small parcel, scaling with weight. **But** JLCPCB's US tariff FAQ (updated March 2026 in the version found) lists advance tariff collection of about **35% for PCB and SMT**, with Section 301 at 25% plus a newer provisional/122 tariff — total tariff exposure quoted around 35%+ depending on product/material. Treat the checkout DDP line, not the bare-board promo price, as the real number.

Sources:
- https://jlcpcb.com/solutions/pcb-prototype-assembly
- https://jlcpcb.com/help/article/pcb-assembly-price
- https://jlcpcb.com/pcb-assembly
- https://JLCPCB.com/help/article/pcb-assembly-faqs
- https://jlcpcb.com/help/article/us-tariff-policy-faq
- https://circuitwish.com/pcb-cost/jlcpcb.html

### 2.2 PCBWay assembly (China) — credible second quote

- **Minimums/promo:** assembly advertised from **$29 for 1–20 pieces** (SMT labour/setup promo; boards and parts excluded), turnkey/kitted/hybrid models, 1–10,000+ pieces, lead time quoted 2 days–3 weeks depending on complexity; typical PCBA lead 3–5 days once parts are kitted.
- **Strengths:** more flexible sourcing beyond a single library (turnkey procurement from their supplier network), better for odd through-hole/mechanical parts, human review of BOMs. Component markup on turnkey typically higher than JLCPCB's library pricing (third-party comparisons estimate 10–30%).
- **Weaknesses:** less transparent published pricing — the real number comes from a quote review; customs/duties not always included in calculator prices, so compare **landed DDP totals**, not headline assembly fees.
- **Use for SquirrelSynths:** get a parallel quote for the same Gerber/BOM at qty 10 and 50, especially if a chosen pot/switch isn't in JLCPCB's library. PCBWay is the natural fallback if GateRunner needs a specific button/switch JLCPCB can't supply.

Sources:
- https://www.pcbway.com/
- https://electroniccomponent.com/jlcpcb-vs-pcbway-vs-nextpcb-pcba-comparison-2026/
- https://pamfinds.com/guides/best-pcb-assembly-services/

### 2.3 US assembly: MacroFab and Screaming Circuits — prototype/fallback only

- **MacroFab (Houston, TX):** no contracts, no minimums, itemised online quote in under ~15 minutes from BOM + design files; turnkey plus consigned inventory. Being in Texas, freight to Louisiana is short and there is no import tariff on assembly.
- **Screaming Circuits (Milwaukie, OR):** minimum order size of **one**, full/partial/customer-supplied turnkey, fast turns once materials arrive.
- **The catch is fixed cost:** US shops carry setup/NRE that third-party comparisons put around **$150–$600+ per job** (one US maker publishes $600–$1,750 NRE), and per-board assembly for a simple board at qty 100 around **$25–$50** in the US vs $5–$15 in China. At qty 10, a GateRunner-class board could plausibly land at $60–110 per unit before panel and packing.
- **Use for SquirrelSynths:** (a) a sanity-check quote — MacroFab's instant quote is free information; (b) if tariffs spike or a China shipment goes wrong mid-launch; (c) possibly a small "Made in USA" premium run later. Not the volume route at $89–149 retail.

Sources:
- https://suppliers.ai/blog/best-electronics-contract-manufacturers-for-hardware-startups
- https://suppliers.ai/electronics-contract-manufacturers
- https://ctrlcpcb.com/pcb-assembly-service-cost/
- https://kibeloco.com/blog/top-10-small-batch-pcba-suppliers-2026/

### 2.4 Assembly comparison table

| Factor | JLCPCB Economic | PCBWay turnkey | MacroFab / Screaming Circuits (US) |
|---|---|---|---|
| Minimum | 2 boards (Economic to 50) | ~1–5 boards | 1 board / no minimum |
| Setup + stencil | ~$9.71 published | Promo $29 assembly for 1–20; real quote varies | ~$150–600+ NRE/setup typical |
| Per-joint SMT | $0.0016 | In quote | In per-board labour |
| Parts sourcing | LCSC library; $3.07/extended part number feeder fee | Their network, 10–30% markup est. | Turnkey w/ markup, or consigned |
| Through-hole | Wave + hand, ~$3.50/order + per-joint | Machine + hand | Yes |
| Factory lead time | ~4–5 days to ship (typical) | ~3–5 days assembly + sourcing | Days once kitted; quote fast |
| Door-to-Louisiana | ~1.5–3 weeks, DDP, ~35% tariff pre-collected | Similar; verify DDP | ~1 week, no import tariff |
| Best for | **Main production route** | Second quote / odd parts | Prototypes, fallback, USA premium |

---

## 3. Front panel fabrication

| Option | What you get | Indicative cost | Notes |
|---|---|---|---|
| **FR-4 PCB panel (JLCPCB)** | 1.6 mm board, black/white mask, silkscreen or mask-reveal graphics, drilled holes, routed outline | ~$2–5 ea at qty 10; ~$1.50–3 at 50–100 | Cheapest, ships with the PCBA order, graphics registration excellent. Feels like a PCB, not metal — many boutique modules ship exactly this. Order 2 mm if offered for stiffness |
| **Aluminium-core PCB panel (JLCPCB)** | Metal substrate, white primer + black mask graphics can look very sharp | Similar to FR-4 at small sizes; one documented example: 5 panels for $37 total ($7.40 ea) for a larger panel | One layer, non-plated holes only — fine for a panel. Nice upgrade once design is frozen |
| **SendCutSend (US laser cutting)** | Real aluminium sheet, powder-coat options, no printed graphics (laser marking options vary) | $39 order minimum; small parts example ~$8.50 ea, falling steeply with quantity; standard orders ship in 2–4 days, free US shipping over $39 | Great for blank/metal-feel panels; legends then need printing/engraving elsewhere, which adds a vendor and alignment step |
| **Front Panel Express (US CNC)** | Milled aluminium, engraved paint-filled legends, countersinks — the premium look | One-off fancy panels commonly $55–140 in user reports; per-unit falls with quantity but stays the expensive option | Beautiful, and the software quotes before you commit. Use for a flagship/limited edition, not the first utility run |

Sources:
- https://blog.gremblor.com/2024/03/precision-current-reference/
- https://tekenza.com/blog/best-sheet-metal-fabrication-companies/
- https://bytvio.com/blog/best-sheet-metal-fabrication-companies/
- https://www.informaticait.it/en/news/aluminium-pcb-for-high-power-leds

**Recommendation:** launch on black FR-4 PCB panels (charcoal/orange SquirrelSynths livery will read beautifully in silkscreen), offer/upgrade to aluminium-core PCB panel once the design is frozen, and keep SendCutSend/FPE in the back pocket. Panel and PCB arriving in one box from one vendor is worth a lot at one-person scale.

**Panel/PCB mechanical spec to design to:** 3U height 128.5 mm; width per HP 5.08 mm (8 HP ≈ 40.3 mm panel). PCB slightly narrower than panel, depth target ≤ 35 mm behind panel for skiff friendliness. Mounting holes Ø3.2 mm on the standard grid.

---

## 4. Component sourcing

**Design-to-library is the whole game.** Every part gets an LCSC number; prefer Basic parts (no feeder fee), accept Extended for the MCU, jacks, pots, buttons (budget ~$3.07 per unique extended type per order).

Key part classes and price anchors found:

| Part | Anchor price | Source note |
|---|---|---|
| RP2040 MCU | ~$0.73–0.99 at LCSC/JLCPCB (extended part C2040) | Needs external QSPI flash + 12 MHz crystal; a complete minimal RP2040 system BOM was costed at ~$3.47/board in parts |
| ATmega328P | ~$1.70–1.95 (TQFP) | No external flash needed, Arduino-friendly, but 5 V-centric and pricier per chip than RP2040; RP2040 wins on cost + USB flashing |
| W25Q-series flash, crystal, regulator, passives | ~$1–2 total | Mostly Basic parts |
| SMD Eurorack jack (PJ301CM type) | ~$0.24–0.34 at JLCPCB | Compare through-hole PJ301M-12 at $1.09 from AI Synthesis (US) or £0.29–0.38 bulk from Thonk (UK) — library SMD is cheaper *and* factory-soldered |
| Pots | Alpha 9 mm through-hole $2.49–3.49 (AI Synthesis); SMD PTV09-type ~$1.17–1.31 at Mouser/DigiKey; Thonk small Alpha ~£0.90 ex-VAT | Specify an SMD pot stocked at LCSC; verify shaft/knob fit with samples |
| Knobs | ~$1.00–1.25 ea (AI Synthesis 1510/1900H styles $1.25) | Buy in US/EU bulk; push-on, no soldering, your job only |
| LEDs, buttons, switches | Cents to ~$0.60 ea depending on type | 8 buttons+LEDs is GateRunner's biggest parts-cost block after jacks/pots |
| Power header, ribbon cable | Header cents; pre-made keyed 10-pin cable ~$1–2 in bulk | Buy cables pre-made — crimping your own is seated work but fiddly and unnecessary |

Sources:
- https://www.circuitsnips.com/search?tag=bootsel
- https://aisynthesis.com/product/3-5mm-eurorack-jack-thonk-pj301m-12/
- https://aisynthesis.com/accessories/?currency=USD
- https://www.thonk.co.uk/?amp;ixwps=1&amp;orderby=date-DESC&amp;post_type=product&amp;wps-attributes=1&amp;wps-categories=1&amp;wps-content=1&amp;wps-excerpt=1&amp;wps-sku=1&amp;wps-tags=1&amp;wps-title=1&s=thonkicon
- https://tzdm.zudolab.dev/docs/project/hand-parts/

**What to buy separately (not from the assembler):** knobs, jack nuts/washers if not included, standoffs/screws, power ribbon cables, boxes, foam, printed quick-start cards, labels. US synth-DIY suppliers (AI Synthesis, Thonk via import, Tayda, SynthCube) cover all of it; order these while the PCBA is in transit.

**Stock risk:** library stock changes daily. Before ordering, check every extended part's stock covers the run plus spares; for a hot part (the SMD jack example had only ~150 in stock when checked), pre-buy into the JLCPCB parts library. Never design around a single-source part with low stock without a footprint-compatible alternative.

---

## 5. What you personally do (seated, no soldering)

Per module, once the process is dialled in — target **8–15 minutes**, batchable in seated sessions with breaks:

1. **Inspect** (1 min): visual check under a desk lamp/magnifier — missing parts, bent header, panel scratches. Photograph any defect for a factory claim before touching it.
2. **Flash firmware — GateRunner only** (1–2 min): plug USB-C, hold BOOTSEL (or use a pre-loaded bootloader so it's drag-and-drop), copy the `.uf2`, unplug. A cheap pogo-pin jig + script can cut this to seconds later; not needed for qty 10–50.
3. **Fit panel** (2–4 min): slip panel over jack bushings/pot shafts, start all jack nuts by hand, snug with a nut driver (finger-tight plus a nudge — over-torque cracks PCB panels), fit two standoff screws.
4. **Knobs** (1 min): push on, check pointer alignment at centre detent/min-max.
5. **Test** (2–4 min): plug into a test rack or bench supply with current limiting. Check current draw is sane, then function: GateRunner — clock in, step through all 8, toggle each button, gate out fires; divider — each output divides; mixer — each channel passes audio/CV, no crackle at pot extremes. A printed one-page test script per module keeps this foolproof on tired days.
6. **Pack** (2 min): module + power cable + quick-start card in box/bag, label, done.

Batch reality: **10 units = one relaxed afternoon. 50 = several seated sessions across a week. 100 = the point where final assembly/testing, not parts, becomes your bottleneck** — that's when a test jig, pre-flashed MCUs, or paying a local helper/assembler for final assembly earns its keep. Design the test script and jig *before* the 100 run, not during it.

What you never do: solder, crimp power cables, drill panels, trim leads, or rework a defective board. Defective units get quarantined, photographed, and either factory-credited, sold as blems only if fully functional, or scrapped — budget a 2–5% fallout rate into pricing.

---

## 6. BOM and per-unit cost model

### 6.1 Assumed designs

- **GateRunner (8 HP):** RP2040 + flash + crystal + 3.3 V regulator, USB-C, 8 SMD buttons, 8 LEDs, clock in / reset in / gate out (3 SMD jacks), 1 pot (length or probability), keyed 2×5 power header, reverse-polarity + input/output protection, ~90–130 placements.
- **Utility mixer (6–8 HP):** TL074-class quad op-amp (or 2× dual), 4 SMD pots, 5 SMD jacks (4 in, 1 out), passives, protection, power header, ~50–70 placements. No MCU, no firmware.
- **Clock divider (4–6 HP):** CMOS counter (CD4024/4040 class) + comparator/buffer for clock conditioning, 6–7 SMD jacks, 4–6 LEDs, optional 1 pot/switch, ~50–70 placements. No MCU, no firmware.

### 6.2 Indicative BOM (parts only, per module, qty 50-ish pricing)

| Line | GateRunner | Mixer | Divider |
|---|---:|---:|---:|
| MCU + flash + crystal (or logic/op-amp) | $1.80 | $0.40 | $0.50 |
| Regulator, protection, passives | $0.80 | $0.60 | $0.70 |
| Jacks (SMD, library) | $0.90 (×3) | $1.50 (×5) | $1.90 (×6–7) |
| Pots (SMD) | $1.00 (×1) | $3.20 (×4) | $0–1.00 |
| Buttons/switches + LEDs | $2.40 | $0.10 | $0.40 |
| USB-C, header, misc | $0.60 | $0.20 | $0.20 |
| **Parts subtotal** | **~$7.50** | **~$6.00** | **~$4.70–5.70** |

Pots and jacks dominate. Every pot removed from a design saves roughly a dollar of parts plus a knob plus alignment risk — worth remembering when feature-creep calls.

### 6.3 Landed cost per finished module

Model includes: PCB, PCBA setup/stencil/feeder fees amortised, parts, PCB panel, knobs/nuts/standoffs, power cable, box/card/label, freight to Louisiana, and ~35% DDP tariff on the China goods value. Excludes: your labour, design/engineering time, FCC/EMC testing, payment/platform fees, outbound shipping to customers, returns/warranty, income/sales tax.

| Cost element | GateRunner 10 / 50 / 100 | Mixer 10 / 50 / 100 | Divider 10 / 50 / 100 |
|---|---|---|---|
| PCB + assembly + parts (factory) | $15 / $11 / $9.50 | $12 / $9 / $7.50 | $11 / $8 / $6.50 |
| Panel (FR-4 PCB) | $4 / $2.20 / $1.60 | $4 / $2.20 / $1.60 | $3.50 / $2 / $1.40 |
| Knobs, hardware, cable, packing | $5 / $4 / $3.50 | $6 / $4.50 / $4 | $4 / $3.50 / $3 |
| Freight + tariff (landed uplift) | $6–9 / $4–6 / $3–5 | $5–8 / $3.50–5 / $3–4.50 | $4.50–7 / $3–4.50 / $2.50–4 |
| **Total per finished module** | **$30–38 / $21–27 / $17–23** | **$22–30 / $15–21 / $12–18** | **$20–28 / $14–20 / $11–17** |

Sanity checks against published data: JLCPCB Economic setup+stencil is only ~$9.71, so at qty 50 fixed factory fees are pennies per board — parts, panel, hardware and tariff dominate, exactly as the model shows. A documented 50-board JLCPCB PCBA example (more complex 4-layer board) landed around $11.54/board factory-side before panel/hardware/tariff, consistent with the GateRunner qty-50 factory line: https://shenzhenaihardware.com/pcbway-vs-jlcpcb

**Margin sketch (direct sale, before fees/labour):** GateRunner at $139 retail vs ~$24 landed at qty 50 leaves ~$115 gross per unit to cover platform/payment fees (~10–15% if marketplace), your 10–15 minutes, support, warranty fallout, FCC test amortisation and profit. That is a healthy hobby-scale margin. The same module wholesaled at 60% of retail (~$83) still works at qty 50–100. A mixer at $99 vs ~$18 landed is similar on paper — the difference is sales velocity against Doepfer/Ladik, not margin percentage.

---

## 7. Retail comparables

| Module | Price found | Note |
|---|---:|---|
| Doepfer A-160-1 Clock Divider (4 HP) | $84–87 | The price floor everyone knows |
| Doepfer A-161 Clock Sequencer 8-step (4 HP, needs A-160) | $84–87 | Two modules to do what GateRunner does alone |
| Doepfer A-160-2 Clock Divider II (4 HP) | $123–127 | Shows buyers pay more for modes/features |
| 2hp Div clock divider/multiplier | $119.90 | Compact + voltage control commands a premium |
| Ladik utilities/mixers (various) | ~$49–107 MSRP range | The value-brand benchmark; direct-sale, simple panels |
| Doepfer A-138m Matrix Mixer (20 HP) | ~$202 | Mixers scale with channels/HP |

Sources:
- https://www.sweetwater.com/brand/doepfer/eurorack-modules
- https://www.sweetwater.com/store/detail/A-160-2--doepfer-a-160-2-eurorack-clock-divider-module
- https://www.sweetwater.com/store/detail/2HPDivBK--2hp-div-eurorack-clock-divider-module-black
- https://modulargrid.net/e/vendors/view/215

**Pricing implication:** a no-name utility mixer/divider must be **$89–119** and visibly nicer (panel, feel, one clever feature) to move. GateRunner as an 8-step gate sequencer with buttons, LEDs and firmware personality can credibly sit at **$129–149** direct — it replaces an A-160+A-161 pair ($168+) in one 8 HP module. Don't price below $119: support and returns on a $79 module will eat a one-person shop alive.

---

## 8. Power, safety and certification notes

**Power interface.** Eurorack bus is +12 V / −12 V (optional +5 V) on a 2×5 (10-pin) or 2×8 (16-pin) 2.54 mm header; pins 1–2 are −12 V, 3–8 ground, 9–10 +12 V, and the ribbon's marked conductor is −12 V. A module that uses neither +5 V nor bus CV/gate may use the 10-pin header — do that. Mark the −12 V end on the board, use a shrouded keyed header, supply a keyed cable, and **design the module to survive a reversed ribbon without damage** — it is the commonest field fault. Also protect inputs against ±12 V patching accidents and outputs against shorts; publish current draw per rail on the product page and quick-start card.

Source: https://git.lzxindustries.net/lzx/eurorack-specification/src/commit/72d27fc954da34c52563f98fc7fcc2d770bdea1b/spec/bus-power.md

**No mains = much simpler life.** The module itself never touches mains voltage; the customer's case power supply does, and that supply carries its own safety certification. There is no general US federal requirement for UL listing of a low-voltage Eurorack module sold direct, though marketplaces/retailers can impose their own requirements, and product-liability insurance is worth pricing once sales are real. Do not claim "UL", "CE" or any mark you haven't earned.

**FCC (the one that actually applies).** A digital device (MCU clock above 9 kHz — GateRunner qualifies; a CMOS divider arguably does too) marketed in the US is an unintentional radiator under FCC Part 15 Subpart B and generally needs authorisation via **Supplier's Declaration of Conformity (SDoC)** before marketing, unless an exemption applies. In practice that means EMC emissions testing at an accredited lab (budget roughly **$1,500–4,000** for a simple device — get quotes; this is an estimate, not a sourced price), a compliance statement in the manual, and records kept by the responsible party (you, in the US). A purely analog mixer is the lowest-risk case, but still get a lab's opinion rather than assuming exemption. Many tiny Eurorack makers skip this; that is a risk decision, not a legal conclusion — flag it, decide consciously, and note that a retailer or a complaint can force the issue later. Selling into the EU/UK adds CE/UKCA, RoHS, WEEE and packaging obligations — **sell US-only at first**, use lead-free HASL and RoHS-compliant parts anyway so the door stays open.

Sources:
- https://www.govinfo.gov/content/pkg/CFR-2025-title47-vol1/xhtml/CFR-2025-title47-vol1-sec15-101.html
- https://startupmolding.com/what-is-fcc-part-15/

**Other practicalities:** California Proposition 65 warning if any listed substance is present above thresholds (solder/lead is the usual trigger — another reason for lead-free); Louisiana sales tax / marketplace facilitator rules for direct sales; keep the hobby-scale business framing already decided — nothing in this report changes that, but hardware income is still income for tax purposes. This section is research notes, not legal advice.

---

## 9. Risks and mitigations

| Risk | Impact | Mitigation |
|---|---|---|
| Panel won't fit over soldered jacks/pots | Whole batch unusable | Oversize holes, standoffs, SMD parts with locating features, 10-unit pilot before 50 |
| Key part out of stock at library | Weeks of delay or redesign | Check stock at design freeze; pre-buy extended parts into library; footprint-compatible alternates in BOM notes |
| Tariff rate changes | Landed cost swings 10–35% | DDP checkout so no surprise bills; price with headroom; MacroFab quote as fallback |
| Firmware bug in shipped units | Returns, reputation | USB update path + bootloader; test script; version printed on card; keep 2 spare units |
| Reversed power / patching damage | Dead modules, angry customers | Reverse-polarity protection, input/output protection, keyed header+cable, big -12V marking |
| Assembly defects (cold joints, wrong part) | Fallout 2–5% | AOI is included by factory; your inspection+test catches the rest; photograph and claim |
| Your time/energy at qty 100 | Bottleneck, burnout | Seated batching, test jig, pre-flash, or outsource final assembly; don't pre-sell 100 before pilot proves pace |
| FCC/marketplace compliance demand | Delisting or test bill | Budget SDoC testing into GateRunner pricing; US-only sales; honest labelling |

---

## 10. Recommendation and next steps

**Recommended sequence:**

1. **Freeze a "manufacturable" GateRunner spec** (8 HP, RP2040, SMD jacks/pots/buttons, PCB panel, USB-C) — and, if energy allows, a divider/mixer sibling sharing the same panel/parts language. Design *to the LCSC library* from the first schematic.
2. **Order samples of the mechanical parts first** (SMD jack, pot, button, knob) — a few dollars to verify shaft, bushing, nut and knob fit on the bench before any PCB exists.
3. **Pilot order: 10× PCBA + 10× panels from JLCPCB Economic**, plus knobs/cables/boxes from a US supplier. In parallel, run the same files through MacroFab's instant quote and a PCBWay quote for price truth.
4. **Build/test all 10 seated, timed.** If panel fit, flashing and test go smoothly at ≤15 min/unit, order **50** for launch at **$129–149** direct, US-only, with FCC SDoC testing quoted and scheduled.
5. **Only then** consider aluminium panels, Front Panel Express editions, wholesale, or EU sales.

**Decision needed from the maker:** flagship-first (GateRunner pilot) vs process-first (divider/mixer pilot, GateRunner second). Either way, the factory, panel and no-solder workflow above are the same — the pilot is buying information, not just modules.

---

## Sources

Assembly services and pricing:
- https://jlcpcb.com/solutions/pcb-prototype-assembly
- https://jlcpcb.com/help/article/pcb-assembly-price
- https://jlcpcb.com/pcb-assembly
- https://JLCPCB.com/help/article/pcb-assembly-faqs
- https://jlcpcb.com/help/article/us-tariff-policy-faq
- https://www.pcbway.com/
- https://electroniccomponent.com/jlcpcb-vs-pcbway-vs-nextpcb-pcba-comparison-2026/
- https://pamfinds.com/guides/best-pcb-assembly-services/
- https://suppliers.ai/blog/best-electronics-contract-manufacturers-for-hardware-startups
- https://suppliers.ai/electronics-contract-manufacturers
- https://ctrlcpcb.com/pcb-assembly-service-cost/
- https://kibeloco.com/blog/top-10-small-batch-pcba-suppliers-2026/
- https://circuitwish.com/pcb-cost/jlcpcb.html
- https://shenzhenaihardware.com/pcbway-vs-jlcpcb

Panels and mechanical parts:
- https://blog.gremblor.com/2024/03/precision-current-reference/
- https://tekenza.com/blog/best-sheet-metal-fabrication-companies/
- https://bytvio.com/blog/best-sheet-metal-fabrication-companies/
- https://www.informaticait.it/en/news/aluminium-pcb-for-high-power-leds
- https://aisynthesis.com/product/3-5mm-eurorack-jack-thonk-pj301m-12/
- https://aisynthesis.com/accessories/?currency=USD
- https://tzdm.zudolab.dev/docs/project/hand-parts/
- https://www.breadmodular.com/blog/diy-assembly-guide

Components:
- https://www.circuitsnips.com/search?tag=bootsel

Retail comparables:
- https://www.sweetwater.com/brand/doepfer/eurorack-modules
- https://www.sweetwater.com/store/detail/A-160-2--doepfer-a-160-2-eurorack-clock-divider-module
- https://www.sweetwater.com/store/detail/2HPDivBK--2hp-div-eurorack-clock-divider-module-black
- https://modulargrid.net/e/vendors/view/215

Power and certification:
- https://git.lzxindustries.net/lzx/eurorack-specification/src/commit/72d27fc954da34c52563f98fc7fcc2d770bdea1b/spec/bus-power.md
- https://www.govinfo.gov/content/pkg/CFR-2025-title47-vol1/xhtml/CFR-2025-title47-vol1-sec15-101.html
- https://startupmolding.com/what-is-fcc-part-15/

*All web prices read 31 Dec 2026 from the sources above; factory quotes with final Gerber/BOM/CPL files are the only binding numbers. Cost model assumptions are stated in §6 and should be re-run at quote time, especially tariff and freight lines.*

---

## 11. Addendum (Dec 31, 2026): soldering some yourself, and ordering just one

### Can you order just ONE module?

Short answer: **not assembled, not really — but a 2-board assembled order is
the practical "one module"** (one to keep, one spare/second prototype).

| Route | Minimum | Approx. cost for a GateRunner-class board | Notes |
|---|---|---|---|
| JLCPCB Economic PCBA | **2 assembled** (5 bare PCBs made) | Setup $8.18 + stencil $1.53 + $3.07 per unique Extended part + $0.0016/joint + parts/boards/shipping. Realistic all-in for 2 simple boards: **~$60–110 total** depending on Extended-part count | Cheapest assembled route; design to Basic/Preferred parts to avoid feeder fees |
| PCBWay assembly | Assembly advertised from $29 for 1–20 pcs; bare boards min 5 | **~$90–140** for a tiny run, quote-based | Will quote 1 assembled in principle, but fixed fees make 1 vs 5 nearly the same money |
| Aisler (EU) | Bare boards in sets of 3; assembly available | Assembly estimates ~€130+ for small runs | EU-based; shipping/VAT make it poor value from Louisiana |
| OSH Park (US) | 3 bare boards, $5/sq in for the set, free shipping | GateRunner-size (~8HP, ~3 sq in) ≈ **$15–20 for 3 bare boards**, no assembly | Bare only — you solder everything |
| JLCPCB bare PCBs | 5 boards | **$2–5 + shipping** for 5 | Bare only — you solder everything |

So: a literal single assembled unit exists only as a quote-based PCBWay-style
order and costs about the same as 2–5. The sweet spot for "just one to try"
is **JLCPCB Economic PCBA ×2** — you get a spare for the price of the fixed
fees you'd pay anyway. Fixed fees (setup, stencil, feeder loading) are paid
once per order whether it's 2 boards or 50, which is why per-unit cost
collapses with quantity.

### What if you solder some of it yourself (big components only)?

Three tiers, using the §6 GateRunner model (landed $30–38 @10, $21–27 @50,
$17–23 @100 fully assembled):

1. **Full assembly (current plan):** factory solders everything incl.
   through-hole jacks/pots (hand-soldering labor is only ~$3.50/order at
   JLCPCB). Your time ~8–15 min/unit. No iron touched.
2. **Hybrid — factory SMT, you do big through-hole:** design so the MCU and
   small passives are factory-placed SMD, and only jacks, pots, buttons,
   power header (big pads, 2.54mm+ pitch, nothing tiny) are left for you.
   Savings are small: you avoid maybe **$1–4/unit** of factory hand-solder/
   placement and can source jacks/pots domestically — but you add
   **20–40 min/unit** of seated soldering, plus defect/rework risk on the
   most mechanically stressed joints. At qty 10 that's ~$10–40 saved for
   3–7 hours of iron work. Poor trade unless you enjoy it.
3. **All DIY through-hole:** bare PCBs ($2–5/5 from JLCPCB, or ~$15–20/3
   from OSH Park) + a through-hole-only redesign (DIP/large-pad parts,
   no SMD at all). Parts bought retail in small qty cost *more* per unit
   than LCSC factory pricing, so landed cost at qty 10 is roughly
   **$18–28/unit** — a real saving of ~$8–12/unit vs full assembly at
   qty 10, shrinking to ~nothing at qty 50+ where factory pricing wins.
   Cost: **45–90 min/unit** soldering, bigger board (through-hole is
   bulky — likely 10–12HP instead of 8HP), and every joint is your
   workmanship to warranty.

**Verdict:** soldering saves meaningful money only in the all-DIY tier at
tiny quantities, and it buys that saving with an hour of iron time per unit
and a bigger, less sellable module. The hybrid tier saves almost nothing —
factory hand-soldering of through-hole parts is already nearly free
(~$3.50/order). Recommendation stands: **full assembly, order 2 first**
(~$60–110 all-in) as the "one module" test, then 10, then 50. If the itch
to solder is recreational rather than financial, a through-hole DIY kit
version later is a legitimate second product (kits sell in eurorack), not a
cost-cutting measure.

Sources (read Dec 31, 2026):
- https://jlcpcb.com/solutions/pcb-prototype-assembly (MOQ 2, setup/stencil/joint/hand-solder fees)
- https://jlcpcb.com/blog/reduce-pcb-assembly-cost-prototype (fixed-fee behaviour, feeder loading)
- https://aresbinary.com/blog/best-prototype-pcb-manufacturers/ (PCBWay $29 assembly 1–20pcs, OSH Park $5/sq in ×3, Aisler sets of 3)
- https://circuitwish.com/pcb-prototype-service.html (minimums compared)

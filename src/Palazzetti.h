#ifndef Palazzetti_h
#define Palazzetti_h

#include <Arduino.h>
#include "FumisLink.h"

// Based on version 2.2.1 2024-11-06 15:47:08

class Palazzetti
{
public:
    enum class CommandResult : uint8_t
    {
        COMMUNICATION_ERROR, // default value for negative result if it doesn't match following ones
        BUSY,                // = -20
        UNSUPPORTED,         // = -10
        PARSER_ERROR,        // = -3
        ERROR,               // = -1 and -5
        OK                   // = 0
    };

    // the speed of the stove bus (8N1) and the loopback state are defined by FumisLink (the serial layer)
    static constexpr uint32_t BAUDRATE = FumisLink::BAUDRATE;
    using LoopBack = FumisLink::LoopBack;

private:
    // Fumis bus: see FumisFrame.h for the frames, FumisLink.h for the serial layer

    // true if the date and time can be sent in a SetDateTime frame (years 2000..2099, real calendar date)
    static bool isValidDateTime(uint16_t year, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute, uint8_t second);
    // day of the week of a valid date: 1 = Monday .. 7 = Sunday
    static uint8_t isoWeekDay(uint16_t year, uint8_t month, uint8_t day);

    uint16_t _wAddrFeederActiveTime = 0;
    // sFumisComData.4 and sFumisComData.8: see FumisLink

    // Marks used in the comments:
    //  - (fw): read in the stove firmware, another one can differ
    //  - (library): calculated by this library, not confirmed by the stove

    // myData.32 to myData.4196: Linux only (box model, message queues, serial ports), not needed here

    // int _MBTYPE = 0; // myData.4200  0 for Fumis; 100(0x64) for Micronova (always 0 here: only Fumis is supported)
    // uint16_t _MBTYPEMicronova = 0; // myData.4204  MBTYPE Micronova Only
    uint8_t _HWTYPE = 0; // myData.4208 5, 6 or 7: from the word 0x204C, see readHwType
    // myData.4212
    // myData.4216 + myData.4220: select timeout, see POLL_TIMEOUT_MS and FRAME_TIMEOUT_MS in FumisLink
    char _SN[33] = {0}; // myData.4224 (originally 28 but the iGetSNAtech algorithm writes up to 33)

    // char _LABEL[32]; //myData.4280  Not Used

    // temperatures [C]: what T1, T2, T4 and T5 measure depends on the stove model, see PROBES OF THE HYDRO STOVES below
    float _T1 = 0; // myData.4312 0x200E, NTC probe T01
    float _T2 = 0; // myData.4316 0x2010, NTC probe T02
    float _T3 = 0; // myData.4320 0x200A, thermocouple TC1: flue gas
    float _T4 = 0; // myData.4324 0x200C, thermocouple TC2
    float _T5 = 0; // myData.4328 0x2012, probe T05
    // inputs and outputs: what is connected depends on the stove model
    uint8_t _IN_I01 = 0;  // myData.4332 0x203C bit 0
    uint8_t _IN_I02 = 0;  // myData.4333 0x203C bit 1
    uint8_t _IN_I03 = 0;  // myData.4334 0x203C bit 2 (inverted)
    uint8_t _IN_I04 = 0;  // myData.4335 0x203C bit 3
    uint8_t _OUT_O01 = 0; // myData.4336 0x203E bit 0
    uint8_t _OUT_O02 = 0; // myData.4337 0x203E bit 1
    uint8_t _OUT_O03 = 0; // myData.4338 0x203E bit 2
    uint8_t _OUT_O04 = 0; // myData.4339 0x203E bit 3
    uint8_t _OUT_O05 = 0; // myData.4340 0x203E bit 4
    uint8_t _OUT_O06 = 0; // myData.4341 0x203E bit 5
    uint8_t _OUT_O07 = 0; // myData.4342 0x203E bit 6

    uint16_t _F1V = 0;   // myData.4344 0x2024: fan 1 (combustion) command, 0..255; same as F1RPM when the fan is regulated in RPM (fw)
    uint16_t _F2V = 0;   // myData.4348 0x2026: fan 2 (room) command, 0..255 (fw)
    uint16_t _F1RPM = 0; // myData.4352 0x2028: fan 1 speed (Hall sensor)
    uint16_t _F2L = 0;   // myData.4356 (transcode needed)
    uint16_t _F3L = 0;   // myData.4360
    uint16_t _F4L = 0;   // myData.4364

    uint8_t _BECO = 0; // myData.4368 1 = Eco-mode on: PAR 53 > 0, always with a tank (library)

    uint8_t _PWR = 0; // myData.4369 0x202A: power level 1..5 (fw)
    // uint8_t _RPWR = 0; // myData.4370 (Micronova Only)

    float _FDR = 0; // myData.4372 feeder 1 ON time [s], see _wAddrFeederActiveTime

    uint8_t _PUMP = 0;       // myData.4376 0x2090: water pump rate (fw)
    uint16_t _DP_TARGET = 0; // myData.4380 0x2000: delta-P target (fan 1 table x hPAR 68); on some stoves, minutes before a delayed start
    int16_t _DP_PRESS = 0;   // myData.4384 0x2020: delta-P measured (60 per Pa with the Sensirion SDP610-500Pa sensor), or FlowTronic air flow

    uint16_t _STATUS = 0; // myData.4388 0x201C
    // (fw) 0 off, 1 off (Chrono on), 2 test fire, 3 heat up, 4 fuel ignition, 5 ignition test, 6 burning, 8 burning (flue gas limit),
    // 9 Eco standby, 10 fire stop, 11 clean fire, 12 cooling down (switched on while hot), 17 keep fire,
    // alarms: 239 door (I04), 240 fire error, 241 chimney or stopped by hand before the flame, 243 grate, 244 T2 probe, 245 T5 probe, 246 TC2,
    //         247 security switch (I01), 248 pressure switch, 249 T1 probe, 250 TC1, 252 flue gas alarm, 253 no pellets
    uint16_t _FSTATUS = 0;  // myData.4392 0x2081: read when STATUS is an alarm (library)
    uint16_t _LSTATUS = 0;  // myData.4396 calculated from STATUS and MFSTATUS, see readStatus
    uint16_t _MFSTATUS = 0; // myData.4400 0x2008: only for STOVETYPE 3 and 4 (library)

    float _SETP = 0;          // myData.4420  aka SetPoint
    float _F3S = 0;           // myData.4424
    float _F4S = 0;           // myData.4428
    float _SECO = 0;          // myData.4432 PAR 50: Eco-mode restart offset
    char _STOVE_DATETIME[20]; // myData.4436
    uint16_t _STOVE_WDAY = 0; // myData.4456
    uint8_t _CHRSTATUS = 0;   // myData.4460 0x207E bit 0: 1 = Chrono on
    uint16_t _EFLAGS = 0;     // myData.4464
    // bit 0  (0x0001): T1 out of range
    // bit 1  (0x0002): T2 out of range
    // bit 2  (0x0004): T3 out of range
    // bit 3  (0x0008): T4 out of range
    // bit 4  (0x0010): T5 out of range
    // bit 10 (0x0400): DP pressure out of tolerance
    uint16_t _PQT = 0;       // myData.4468 0x2002: pellets used [kg]; on some stoves, minutes before a delayed stop
    uint16_t _PLEVEL = 0;    // myData.4472 0x203A: distance to the pellets [cm] (PSENSTYPE 1)
    uint16_t _PSENSCSTA = 0; // myData.4476 PSENSTYPE 2: 0 when hPAR 19 has +128 (AUTONOMY_STATUSOFF), else 1 (library)
    uint16_t _PSENSLEMP = 0; // myData.4480 PSENSTYPE 2: 1 = pellets low

    // myData.4484  contains pointer from malloc(0xD0) used to store ChronoData
    // 0->5 : P1->P6
    struct chronoDataProgram
    {
        float CHRSETP;  // chronoData[0->5 * 0x14]
        uint8_t STARTH; // chronoData[0->5 * 0x14 + 4]
        uint8_t STARTM; // chronoData[0->5 * 0x14 + 8]
        uint8_t STOPH;  // chronoData[0->5 * 0x14 + 0x0C]
        uint8_t STOPM;  // chronoData[0->5 * 0x14 + 0x10]
    };
    chronoDataProgram _chronoDataPrograms[6];
    // 0->6 : D1->D7
    struct chronoDataDay
    {
        uint8_t M1; // chronoData[0x78 + (0->6 * 3 + 0) * 4]
        uint8_t M2; // chronoData[0x78 + (0->6 * 3 + 1) * 4]
        uint8_t M3; // chronoData[0x78 + (0->6 * 3 + 2) * 4]
    };
    chronoDataDay _chronoDataDays[7];
    uint16_t _chronoDataStatus; // chronoData[0xCC]

    // space of 0x16 size reserved by malloc in iInit (original)
    uint16_t _IGN = 0;           // myData.4488[0]
    uint16_t _POWERTIMEH = 0;    // myData.4488[1]
    uint16_t _POWERTIMEM = 0;    // myData.4488[2]
    uint16_t _HEATTIMEH = 0;     // myData.4488[3]
    uint16_t _HEATTIMEM = 0;     // myData.4488[4]
    uint16_t _SERVICETIMEM = 0;  // myData.4488[5]
    uint16_t _SERVICETIMEH = 0;  // myData.4488[6]
    uint16_t _ONTIMEM = 0;       // myData.4488[7]
    uint16_t _ONTIMEH = 0;       // myData.4488[8]
    uint16_t _OVERTMPERRORS = 0; // myData.4488[9]
    uint16_t _IGNERRORS = 0;     // myData.4488[10]

    // dword_471C5C // myData.4492 contains pointer from malloc(0x69) used to store Logs

    // myData.4496  (address in psStaticData) : indicates that Static Data are loaded (not needed: initialize() reads them)

    uint16_t _FWDATED = 0; // myData.4500 (psStaticData[4])
    uint16_t _FWDATEM = 0; // myData.4504 (psStaticData[8])
    uint16_t _FWDATEY = 0; // myData.4508 (psStaticData[0xC])

    uint16_t _MOD = 0;  // myData.4512 (psStaticData[0x10]) hPAR 3
    uint16_t _VER = 0;  // myData.4516 (psStaticData[0x14]) hPAR 2
    uint16_t _CORE = 0; // myData.4520 (psStaticData[0x18]) hPAR 4
    // uint16_t pdword_471044 = 0; // myData.4524  Unused variable (always set but never get)
    // uint16_t pdword_471048 = 0; // myData.4528  Unused variable (always set but never get)
    // uint16_t pdword_47104C = 0; // myData.4532  Unused variable (always set but never get)
    // uint16_t pdword_471050 = 0; // myData.4536  Unused variable (always set but never get)

    uint8_t _DSPFWVER = 0; // myData.4540 (psStaticData[0x2C]) 0x2006: display firmware version
    uint8_t _DSPTYPE = 0;  // myData.4541 (psStaticData[0x2D]) first digit of DSPFWVER (library)

    // =================================================================================================================
    // OVERVIEW: HOW PARAMETERS, HIDDEN PARAMETERS AND CONFIGURATIONS WORK TOGETHER
    // =================================================================================================================
    //  +----------------------------+          +-----------------------------------------+
    //  | PARAMETERS (PAR)           |          | HIDDEN PARAMETERS (hPAR)                |
    //  | 1 byte each, from 0x1C00   |          | 1 word each, from 0x1E00                |
    //  |                            |          |                                         |
    //  | Other PAR:                 |          | Other hPAR:                             |
    //  | times, speeds, limits      |          | firmware, display, advanced options     |
    //  |                            |          |                                         |
    //  |                            |          | Configuration table, hPAR 27 to 52:     |
    //  |  +----------------------+  |          |  +----------------+ +----------------+  |
    //  |  | PAR 76 = 1           |--|----------|->| 1 L: hPAR 27   | | 1 H: hPAR 28   |  |
    //  |  | (UICONFIG)           |  |          |  +----------------+ +----------------+  |
    //  |  +----------------------+  |          |  | 2 L: hPAR 29   | | 2 H: hPAR 30   |  |
    //  |                            |          |  +----------------+ +----------------+  |
    //  |                            |          |  | configurations 3 to 13            |  |
    //  |                            |          |  +-----------------------------------+  |
    //  +----------------------------+          +-----------------------------------------+
    //                                                               |
    //                                                               v
    //  +---------------------------------------------------------------------------------+
    //  | Flags of the configuration 1 (example)                                          |
    //  |                                                                                 |
    //  |  L = 17418                                 H = 1                                |
    //  |    +2      fan 1 regulated in pressure       +1  ash extraction                 |
    //  |    +8      room fan                                                             |
    //  |    +1024   setpoint is a room temperature                                       |
    //  |    +16384  advanced combustion control                                          |
    //  +---------------------------------------------------------------------------------+
    //
    // =================================================================================================================
    // PARAMETERS (PAR)
    // =================================================================================================================
    // PAR n: 1 byte each at 0x1C00 + n. A parameter exists or not, and its unit may change, depending on the stove.
    // (Fumis: ...) = other meaning, on stoves with the original Fumis settings.
    // Default units: feeder times 0.1 s, fan speeds 0..255 (command, or pressure / hPAR 68 with a delta-P sensor).
    //
    // --- Ignition ----------------------------------------------------------------------------------------------------
    //     0      Fuel Ignition: max time [min]
    //     1      Fire Check: max time [min] ([s] for a burner or a bakery oven)
    //     2      fuel type in use: 0 = pellets, 1 = user fuel (see 73, 74), 2 = wood
    //     54     flue gas temperature that ends Fire Check [C]
    //     70     Heat Up time [x5 s]
    //     71     Fire Check: gradient time [x6 s]
    //     72     Fire Check: temperature rise [C]
    //
    // --- Feeder 1 ----------------------------------------------------------------------------------------------------
    //     3      Heat Up: OFF time
    //     4      Heat Up: ON time
    //     5      Fuel Ignition: OFF time
    //     6      Fuel Ignition: ON time
    //     7      Fire Check: OFF time
    //     8      Fire Check: ON time
    //     9..17  odd numbers: OFF time of the powers 1..5
    //     10..18 even numbers: ON time of the powers 1..5
    //
    // --- Fan 1 (combustion) ------------------------------------------------------------------------------------------
    //     19     Stop Fire
    //     20     Test Fire
    //     21     Heat Up
    //     22     Fuel Ignition
    //     23     Fire Check
    //     24..28 powers 1..5
    //     40..49 same order as 19..28, when the speed is regulated in RPM [x11.74 RPM]
    //
    // --- Fan 2 (room) ------------------------------------------------------------------------------------------------
    //     29     Test Fire
    //     30     Stop Fire
    //     31     Heat Up
    //     32     Fuel Ignition (min of the rear fans on some models)
    //     33     Fire Check (max of the rear fans on some models)
    //     34..38 levels 1..5
    //     39     High level
    //     58     flue gas temperature that stops it [C]
    //     105    (library) 1..5: min level = power - this value (see _FAN2PWROFFSET) (Fumis: door open, delay before the alarm)
    //
    // --- Setpoint and Eco-mode (0.1 C with a room temperature setpoint, 1 C with a water one) ------------------------
    //     50     restart: below the setpoint by
    //     51     setpoint (0.2 C steps for a room temperature)
    //     53     stop: above the setpoint by (0 = Eco-mode off)
    //     95     hydro stove (setpoint = room): stop when the water is above PAR 52 by [C]
    //     96     hydro stove (setpoint = room): restart when the water is below PAR 52 by [C]
    //     102    antifreeze temperature
    //
    // --- Flue gas ----------------------------------------------------------------------------------------------------
    //     55     power reduced above [x3 C] (Fumis: x2)
    //     56     end of Fire Stop below [C]
    //     57     alarm above [x3 C] (Fumis: x2)
    //     59     fire is out below [C]
    //
    // --- Water -------------------------------------------------------------------------------------------------------
    //     52     hydro stove (setpoint = room): water setpoint, the power is reduced near it [C]
    //     67     pump: slow until this temperature, average of flow and return [C] (Fumis: starts at this water temperature)
    //     68     pump: runs above this temperature, average of flow and return [C] (Fumis: stops below this water temperature)
    //     69     max flow/return difference for the pump modulation [C] (Fumis: return temperature that stops the anti-condensation pump)
    //     84     accumulator tank setpoint [C]
    //     85     min flow/return difference to keep the pump running [C]
    //     86     added to 84 by the stove to get 51 [C]
    //     97     min flow/return difference for the pump modulation [C]
    //
    // --- Cleaning ----------------------------------------------------------------------------------------------------
    //     60     blow cleaning: interval [min]
    //     61     blow cleaning: duration [s]
    //     62     blow cleaning: fan 1 speed
    //     63     air pulse for the cleaning [0.1 s], or time the grate stays open [s]
    //     64     chamber or grate cleaning: time [s] or number of rotations (or number of blow cleanings before an advanced cleaning)
    //     65     ash extraction: duration [s]
    //     66     ash extraction: interval [min]
    //     101    final blow out [s]
    //     103    fan 1 speed in blow out (Fumis: min speed of a modulating pump)
    //     104    fan 1 RPM in blow out [x11.74 RPM] (Fumis: max speed of a modulating pump)
    //
    // --- Safety ------------------------------------------------------------------------------------------------------
    //     78     door open: max time [s] (Fumis: flame sensor level for flame on)
    //     79     delta-P: allowed difference with the target [%], 0 = no check (Fumis: flame sensor level for flame off)
    //     80     delta-P: time before the alarm [min] (Fumis: delay before flame off [s])
    //     81     underpressure setpoint when fan 2 is a chimney fan
    //     82     delta-P: min pressure
    //     83     delta-P: delay before checking the min pressure [s]
    //
    // --- Others ------------------------------------------------------------------------------------------------------
    //     73     user fuel: feeder 1 correction [%]
    //     74     user fuel: fan 1 correction [%]
    //     75     wood: fan 1 correction [%]
    //     76     configuration in use (see UICONFIG)
    //     77     setpoint of the second room (fan 3 on O05)
    //     87     keep fire: fan 1 speed
    //     88     keep fire: feeder ON time
    //     89     keep fire: fan 1 duration
    //     90     fan 1 and pump overrun time [min] (Fumis: keep fire period [min])
    //     91     feeder 2: ON time relative to feeder 1 [%] (0 = continuous), or max tank filling time [x10 s]
    //     92     pellet type 1..3 (see hPAR 53..58)
    //     93     wood type 1..3 (see hPAR 59..61)
    //     94     days before the service message
    //     98     pellet level sensor: distance when full [cm] (LambdaTronic: O2 target [0.1 %])
    //     99     pellet level sensor: distance when low [cm] (LambdaTronic: sampling time [s])
    //     100    pellet level sensor: distance when empty [cm] (LambdaTronic: fan 1 range [%])

    // myData.4544 contains pointer to malloc(0x6A) (set up in iInit in original)
    uint8_t _PARAMS[0x6A]; // myData.4544 (psStaticData[0x30])

    uint8_t _paramsBufferSize = 0x6A; // myData.4548 (psStaticData[0x34]) set up in iInit in original for sizing PARAMS (and LIMMAX and LIMMIN) malloc

    // =================================================================================================================
    // HIDDEN PARAMETERS (hPAR)
    // =================================================================================================================
    // hPAR n: 1 word each at 0x1E00 + 2 x n.
    //
    //     2      VER
    //     3      MOD
    //     4      CORE
    //     5      firmware date: day
    //     6      firmware date: month
    //     7      firmware date: year
    //     10     Test Fire time [s]
    //     11     first power level when Burning starts
    //     15     max feeder 1 period
    //     17     UiConfiguration1: settings of the Premium displays, not used by the stove
    //     18     UiConfiguration2: high byte = NOMINALPWR (library)
    //     19     UiConfiguration3:
    //            +1   DEC/SPEEDLOOP_DISABLE: room setpoint in whole degrees on the standard display
    //            +2   AUTONOMY_ENABLE: fuel autonomy                               -> AUTONOMYTYPE
    //            +4   MANUAL_FEED_ENABLE: manual feed on the standard display
    //            +8   ANTI_FREEZE_ENABLE: antifreeze (PAR 102)
    //            +16  SILENTABLE_ENABLE: the room fan can be switched off          -> FAN2LMIN = 0
    //            +32  I01BEEP_ENABLE
    //            +64  MANUAL_GRATE
    //            +128 AUTONOMY_STATUSOFF                                           -> PSENSCSTA = 0
    //            high byte, bits 0..5: PAR 53 set by the Premium displays when the configuration is changed (L +1024 and +32)
    //     20     UiConfiguration4: power shown in kW by the standard display (0 = off)
    //            high byte, bits 0..5: PAR 53 set by the Premium displays when the configuration is changed (without L +1024)
    //     21     time between two fan 1 regulation steps
    //     22     delay between two power changes [s]
    //     25     (fw) Hall sensor of fan 1: pulses per turn
    //     27..52 configuration table: 13 entries of 2 words (L, H), 12 predefined and 1 custom, see "CONFIGURATIONS"
    //     53     pellet type 1: feeder factor [%]
    //     54     pellet type 1: fan 1 factor [%]
    //     55     pellet type 2: feeder factor [%]
    //     56     pellet type 2: fan 1 factor [%]
    //     57     pellet type 3: feeder factor [%]
    //     58     pellet type 3: fan 1 factor [%]
    //     59..61 wood types 1..3: fan 1 factor [%] (multi-fuel)
    //     63     advanced controller options 3: see "hPAR 63" after this table
    //     65     full magazine feeder
    //     66     fuel autonomy: feeder time from a full tank to low [x25.6 s]
    //     67     fuel autonomy: feeder time from a full tank to empty [x25.6 s]
    //     68     delta-P or air flow of 1 unit of the fan 1 parameters
    //     70     (fw) modulating pump: max rate
    //     71     (fw) modulating pump: min rate
    //     75     fan 1 regulation: max command, divided by 4 (900 = 225, see F1V)
    //     76     fan 1 regulation: min command, divided by 4
    //     84     fan 1 regulation: Kp
    //     85     fan 1 regulation: bias step (Ki)
    //     86     fan 1 regulation: Kd
    //     87     fan 1 regulation: bias step delta
    //     88     fan 1 speed when its sensor fails: Stop Fire
    //     89     fan 1 speed when its sensor fails: Test Fire
    //     90     fan 1 speed when its sensor fails: Heat Up
    //     91     fan 1 speed when its sensor fails: Fuel Ignition
    //     92     fan 1 speed when its sensor fails: Fire Check
    //     93..97 fan 1 speed when its sensor fails: powers 1..5
    //     98     fan 1 speed when its sensor fails: blow cleaning
    //     99     fan 1 speed when its sensor fails: keep fire
    //     100    feeder rotations per minute
    //     101    feeder grams per turn
    //     102    limits of PAR 50, water
    //     103    limits of PAR 51, water
    //     104    limits of PAR 50, room
    //     105    limits of PAR 51, room
    //     106    advanced controller options 2: see "hPAR 106" after this table
    //     107    pellet temperature that triggers the backfire protection [C]
    //     108    max water temperature [C]
    //     109    advanced controller options: see "hPAR 109" after this table
    //     110    (fw) 0xAA = the parameters are initialized
    //
    // --- hPAR 63: advanced controller options 3 ----------------------------------------------------------------------
    //     +1     air compressor on O06 and its valve on O07
    //     +2     feeder 2 on O07 instead of O06
    //     +4     pump never runs when the stove is off
    //     +8     PAR 54, 56 and 59 are differences between flue gas and water
    //     +16    not used
    //     +32    chamber cleaning before each start instead of after each stop
    //     +64    not used
    //     +128   PI regulation of the air flow (hPAR 21, 84, 85)
    //     +256   burner: flame sensor on T02 instead of T05
    //     +512   air pulse after PAR 64 blow cleanings, stove stopped meanwhile (valve on O03)
    //     +1024  chamber cleaning motor braked at the end of its cycle
    //     +2048  fan 1 runs during manual feeding
    //     +4096  anti-condensation pump on O07 instead of O06
    //     +8192  reverse manual feeding on O05
    //
    // --- hPAR 106: advanced controller options 2 (word 0x1ED4) -------------------------------------------------------
    //     +1     no restart after a power cut
    //     +2     fan 1 PWM signal on F03
    //     +4     fan 2 driven by pulses
    //     +8     ash extraction on O07 instead of O03
    //     +16    PAR 101 x5
    //     +32    PAR 70 x5
    //     +64    PAR 63 x100
    //     +128   chamber cleaning on O07 instead of O06
    //     +256   water pump on O07 instead of O05
    //     +512   grate cleaning on O06 and O07 after PAR 64 blow cleanings
    //     +1024  other fan 1 RPM regulation (hPAR 84..87)
    //     +2048  blow cleaning: fan speed depends on the power, pellets can be fed (hPAR 4, 5)
    //     +4096  3-way valve on O06, driven by I04
    //     +8192  external heater on O07 when the water is below PAR 67
    //     +16384 obsolete
    //     +32768 fan 3 on O05 with its own room setpoint (PAR 77)              -> FAN2TYPE 3
    //
    // --- hPAR 109: advanced controller options -----------------------------------------------------------------------
    //     +1     linear triac output (default)
    //     +2     air pulse at the start of the blow out
    //     +4     two independent pumps: O07 on T1 (PAR 69), O05 on T2 (PAR 67, 68)
    //     +8     multi-fuel: goes from wood to pellets by itself
    //     +16    feeder 1 PWM signal on F03
    //     +32    feeder 2 runs until the stove has cooled
    //     +64    fan 2 is a chimney fan, at full speed in the blow out
    //     +128   burner: goes back to Heat Up when the flame is lost, instead of an alarm
    //     +256   cleanings allowed at night (20:00 - 09:00)
    //     +512   PAR 81 x10
    //     +1024  fan 2 is a chimney fan, replaces fan 1 in keep fire
    //     +2048  fuel autonomy based on the pellet level
    //     +4096  feeders 1 and 2 never run together
    //     +8192  combustion chamber temperature control: feeder 1 modulated
    //     +16384 blow cleaning interval counts the feeder OFF time only
    //     +32768 other air flow regulation (obsolete: see hPAR 63 +128)
    //
    // =================================================================================================================
    // CONFIGURATIONS (hPAR 27 to 52, selected by UICONFIG = PAR 76)
    // =================================================================================================================
    // Each configuration is a set of 32 flags, stored as two 16-bit words. Fumis names them "Configuration n L"
    // and "Configuration n H": Configuration 1 L = hPAR 27, 1 H = hPAR 28, 2 L = hPAR 29, 2 H = hPAR 30...
    // UICONFIG (PAR 76) = n selects the configuration n: L = hPAR 25 + 2n, H = hPAR 26 + 2n.
    // (fw) The stove also uses the entry 1 when PAR 76 is 0. It copies the entry to 0x2092 (L) and 0x2094 (H).
    //
    // --- Configuration L flags ---------------------------------------------------------------------------------------
    //     +1     (fw) fan 1 regulated in RPM (Hall sensor)
    //     +2     (fw) fan 1 regulated in pressure or air flow (delta-P sensor or FlowTronic)
    //     +4     (fw) fan 2 with another logic than +8, depends on the stove
    //     +8     (fw) room fan (fan 2)                                             -> FAN2TYPE
    //     +16    (fw) fan 2 is a chimney fan regulated in pressure (PAR 81)
    //     +32    (fw) water pump: hydro stove                                      -> STOVETYPE
    //     +64    room probe is T5                                                  -> MAINTPROBE
    //     +128   (fw) probe T02 is connected (alarm if it fails)
    //     +256   (fw) multi-fuel (wood / pellets)
    //     +512   unknown
    //     +1024  (fw) "Stove" mode: setpoint is a room temperature                 -> FLUID
    //            (else "Boiler" or "Burner" mode: water temperature)
    //     +2048  (fw) burner: flame sensor instead of the flue gas temperature
    //     +4096  (fw) FlowTronic: air flow sensor instead of the delta-P one
    //     +8192  (fw) starts like with wood (PAR 2 = 2): goes to Burning at once when the flue gas is hot
    //     +16384 (fw) advanced combustion control: continuous power, feeder times calculated between the powers 1 and 5
    //     +32768 (fw) coil accumulator (with H +4096)
    //
    // --- Configuration H flags ---------------------------------------------------------------------------------------
    //     +1     (fw) ash extraction on O03 (PAR 65, 66)
    //     +2     (fw) I04 counts the grate rotations (PAR 64)
    //     +4     (fw) I04 is a door switch, without +2 and +16 (STATUS 239 when open too long)
    //     +8     unknown
    //     +16    (fw) I04 is a pellet level switch                                 -> PSENSTYPE
    //     +32    (fw) external power control: 0-5 V input
    //     +64    (fw) feeder 2 (PAR 91), then no alarm from the pellet level switch
    //     +128   (fw) room fans 3 and 4 (with L +8); the room probe is then T5     -> FAN2TYPE 3..5, MAINTPROBE
    //     +256   (fw) LevelTronic: pellet distance sensor (PAR 98..100)
    //     +512   (fw) air pulse or grate cleaning (PAR 63)
    //     +1024  (fw) modulating water pump (hPAR 70, 71)
    //     +2048  (fw) external room thermostat (I03 or T05), room probe ignored    -> FAN2MODE
    //     +4096  (fw) accumulator tank: the setpoint is PAR 84, unless L +1024     -> FLUID
    //     +8192  (fw) setpoint x5 compared to T4
    //     +16384 LambdaTronic: fan 1 regulated on the flue gas oxygen (PAR 98..100)
    //     +32768 unknown
    //
    // --- Fumis configurations ----------------------------------------------------------------------------------------
    //   Default ones (info sheet of the Alpha V2), each brand can change them:
    //     1  basic pellet stove
    //     2  pellet stove with a second ambient fan
    //     3  water stove
    //     4  basic pellet boiler
    //     5  pellet boiler, automatic chamber cleaning
    //     6  pellet boiler, back water management
    //     7  pellet boiler, automatic chamber cleaning, ash extraction
    //     8  basic pellet burner
    //     9  pellet burner, water pump, compressed air cleaning
    //     10 basic firewood boiler
    //     11 combined boiler, automatic chamber cleaning
    //     12 firewood boiler, back water management
    //     13 customized (bakery oven...)
    //
    // --- Palazzetti hydro configurations -----------------------------------------------------------------------------
    //   Hydro stoves and boilers (installation manuals: Ginger / Elisabeth Idro, CT PRO, JP, KP,
    //   JPS). The room probe is moved into the tank for 3 and 4, so both are T5.
    //   The numbers are a Palazzetti choice, not the Fumis ones above.
    //     1  external room thermostat, or none
    //            setpoint: water, stops on: thermostat or water
    //            (fw) L +32, H +2048
    //     2  radiators, room probe
    //            setpoint: room, stops on: room (Eco-mode)
    //            (fw) L +32 +1024
    //     3  storage tank with coil
    //            setpoint: tank (PAR 84), stops on: tank
    //            (fw) L +32 +32768, H +4096
    //     4  storage tank without coil
    //            setpoint: tank (PAR 84), stops on: return water
    //            (fw) L +32, H +4096
    //
    // =================================================================================================================
    // PROBES OF THE HYDRO STOVES
    // =================================================================================================================
    //     T1 = supply water, T2 = return water, T5 = room or accumulator tank.
    //     On some stoves with a room temperature setpoint: T1 = room, T5 = water (see readRoomProbe).
    //     (fw) 0x2022 = room temperature used by the stove (same value as the room probe).
    //
    // =================================================================================================================
    // DIFFERENCES ON SOME STOVES
    // =================================================================================================================
    //     0x2000         DPT       minutes before a delayed start, 0xFFFF = none (so DPT and the DP bit of EFLAGS mean nothing)
    //     0x2002         PQT       minutes before a delayed stop, 0xFFFF = none; the pellets used are at 0x209E
    //     0x209A         FDR       feeder time, but this library reads 0x1FAE when CORE is 0 and VER is below 35
    //     0x200E, 0x2012 T1, T5    see PROBES OF THE HYDRO STOVES; T1 is replaced by the word written to 0x20A2 on the bus (0.1 C), for a limited time
    //     hPAR 4                   blow cleaning at power 5: fan 1 speed + 256 x its speed when the sensor fails (see hPAR 106 +2048)
    //     hPAR 5                   blow cleaning at power 5: pellets fed (0 = none)
    //     hPAR 6                   feeder 1 turning continuously at a variable speed, Hall sensor on I04 (0 = off)
    //     PAR 3                    igniter delay [x5 s]
    //     PAR 5                    temperature difference that ends Fuel Ignition [C]
    //     PAR 6                    Ignition Test: feeder ON time
    //     PAR 7                    Ignition Test: max time [min]
    //     PAR 8                    Ignition Test: feeder ON time after PAR 54
    //     PAR 9                    delta-P before the start
    //     PAR 103, 104             min and max rate of the modulating pump (hPAR 70 and 71 are not used)

    // myData.4552 contains pointer to malloc(0xDE) (set up in iInit in original by 0x6F * 2)
    uint16_t _HPARAMS[0x6F]; // myData.4552 (psStaticData[0x38])

    uint8_t _hparamsBufferSize = 0x6F; // myData.4556 (psStaticData[0x3C]) set up in iInit in original for sizing HPARAMS malloc

    // type of stove and accessories: calculated by this library (except UICONFIG, SPLMIN and SPLMAX), see readStoveConfiguration and readStaticData
    uint16_t _FLUID = 0; // myData.4560 (psStaticData[0x40]) what the setpoint controls: 0 = room (PAR 51, 0.2 C steps), 1 = water (PAR 51, 1 C), 2 = accumulator tank (PAR 84, 1 C)
    // uint8_t _LIMMAX[0x6A]; // mydata.4564 (psStaticData[0x44]) not stored: only SPLMAX (byte 0x33 or 0x54) is read, see readStaticData
    // uint8_t _LIMMIN[0x6A]; // mydata.4568 (psStaticData[0x48]) not stored: only SPLMIN (byte 0x33 or 0x54) is read, see readStaticData
    uint8_t _SPLMIN = 0;        // myData.4572 (psStaticData[0x4C]) (SetPointLimitMin)
    uint8_t _SPLMAX = 0;        // myData.4576 (psStaticData[0x50]) (SetPointLimitMax)
    uint16_t _PSENSTYPE = 0;    // myData.4580 (psStaticData[0x54]) pellet level sensor: 0 = none, 1 = LevelTronic, 2 = capacitive switch
    uint8_t _UICONFIG = 0;      // myData.4584 (psStaticData[0x58]) PAR 76: configuration in use, see CONFIGURATIONS above
    uint8_t _BLEMBMODE = 0;     // myData.4585 (psStaticData[0x59]) wireless accessories supported by the board (7 or 17 = yes)
    uint8_t _BLEDSPMODE = 0;    // myData.4586 (psStaticData[0x5A]) wireless accessories supported by the display (7 or 17 = yes); remote temperature probes when equal to BLEMBMODE
    uint8_t _MAINTPROBE = 0;    // myData.4587 (psStaticData[0x5B]) probe of the main temperature: 0 = T1, 4 = T5
    bool _roomProbeFound = true; // false until readRoomProbe can tell T1 from T5 (hydro stoves with a room setpoint)
    uint8_t _STOVETYPE = 0;     // myData.4588 (psStaticData[0x5C]) 1, 3, 5, 7, 8 = air; 2, 4, 6 = hydro; 3, 4 = multifire; 7, 8 = no switch on / off; 8 = no power level
    uint8_t _FAN2TYPE = 0;      // myData.4589 (psStaticData[0x5D]) room fans: above 1, 2 and 3 = first, second and third fan
    uint8_t _FAN2MODE = 0;      // myData.4590 (psStaticData[0x5E]) extra levels of the room fan: 1 = none, 2 = Auto, 3 = Auto and High, 4 = proportional; only 1 or 3 here
    uint8_t _CHRONOTYPE = 0;    // myData.4591 (psStaticData[0x5F]) above 1 = Chrono, always 2 here
    uint8_t _AUTONOMYTYPE = 0;  // myData.4592 (psStaticData[0x60]) 2 = fuel autonomy, else 1
    uint8_t _NOMINALPWR = 0;    // myData.4593 (psStaticData[0x61]) [kW]
    uint8_t _FAN2PWROFFSET = 0; // myData.4594 (psStaticData[0x62]) byte_471CC2: _PARAMS[0x69] when 1..5, room fan min level = power - this value
    uint8_t _FAN2LMIN = 0;      // myData.4595 (psStaticData[0x63]) FANLMINMAX[0]
    uint8_t _FAN2LMAX = 0;      // myData.4596 (psStaticData[0x64]) FANLMINMAX[1]
    uint8_t _FAN3LMIN = 0;      // myData.4597 (psStaticData[0x65]) FANLMINMAX[2]
    uint8_t _FAN3LMAX = 0;      // myData.4598 (psStaticData[0x66]) FANLMINMAX[3]
    uint8_t _FAN4LMIN = 0;      // myData.4599 (psStaticData[0x67]) FANLMINMAX[4]
    uint8_t _FAN4LMAX = 0;      // myData.4600 (psStaticData[0x68]) FANLMINMAX[5]

    // char _MAC[19]; // myData.4601 (psStaticData[0x69])

    FumisLink _link; // serial layer

    int isValidSerialNumber(char *SN);
    uint16_t transcodeRoomFanSpeed(uint16_t roomFanSpeed, bool decode);
    void fillFwDate(char (&FWDATE)[11]);

    static CommandResult fumisResult(FumisLink::Result res);
    CommandResult fumisComReadBuff(uint16_t addrToRead, uint8_t (&buf)[FumisFrame::DATA_SIZE]);
    CommandResult fumisComReadByte(uint16_t addrToRead, uint16_t *data);
    CommandResult fumisComReadWord(uint16_t addrToRead, uint16_t *data);
    CommandResult fumisComSetDateTime(uint16_t year, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute, uint8_t second);
    CommandResult fumisComWriteByte(uint16_t addrToWrite, uint16_t data);
    CommandResult fumisComWriteWord(uint16_t addrToWrite, uint16_t data);

    CommandResult readBytes(uint16_t addr, uint8_t *dst, uint16_t count);
    CommandResult readChronoData();
    CommandResult readDPress();
    CommandResult readDateTime();
    CommandResult readFanLevels();
    CommandResult readFans();
    CommandResult readHiddenParams();
    CommandResult readHwType();
    CommandResult readIO();
    CommandResult readParams();
    CommandResult readPelletLevel();
    CommandResult readPelletQtUsed();
    CommandResult readPower();
    CommandResult readPumpRate();
    CommandResult readRoomProbe();
    CommandResult readSN();
    CommandResult readSetPoint();
    CommandResult readStaticData();
    CommandResult readStatus();
    CommandResult readStoveConfiguration();
    CommandResult readTemperatures();
    CommandResult updateErrorFlags();
    void updateFanLimits();
    CommandResult writeFan3(uint16_t fan3Speed);
    CommandResult writeFan4(uint16_t fan4Speed);
    CommandResult writePower(uint16_t powerLevel);
    CommandResult writeRoomFan(uint16_t roomFanSpeed);
    CommandResult writeSetPoint(uint8_t setPoint);
    CommandResult writeSetPoint(float setPoint);

    bool _isInitialized = false;

public:
    struct AllStatusData
    {
        int MBTYPE;
        uint16_t MOD, VER, CORE;
        char FWDATE[11];
        char APLTS[20];
        uint16_t APLWDAY;
        uint8_t CHRSTATUS;
        uint16_t STATUS, LSTATUS, FSTATUS;
        bool isMFSTATUSValid;
        uint16_t MFSTATUS;
        float SETP;
        float SECO;
        uint8_t BECO;
        uint8_t PUMP;
        uint16_t PQT;
        uint16_t F1V, F1RPM;
        uint16_t F2L, F2LF;
        uint16_t FANLMINMAX[6];
        uint16_t F2V;
        bool isF3LF4LValid;
        uint16_t F3L, F4L;
        uint8_t PWR;
        float FDR;
        uint16_t DPT;
        int16_t DP;
        uint8_t IN; // IN_I04<<3 | IN_I03<<2 | IN_I02<<1 | IN_I01
        bool isPLEVELValid;
        uint16_t PLEVEL;
        bool isPSENSCSTALEMPValid;
        uint16_t PSENSCSTA, PSENSLEMP;
        uint8_t OUT; // OUT_O07<<6 | OUT_O06<<5 | OUT_O05<<4 | OUT_O04<<3 | OUT_O03<<2 | OUT_O02<<1 | OUT_O01
        float T1, T2, T3, T4, T5;
        uint16_t EFLAGS;
        bool isSNValid;
        char SN[28];
    };

    struct AllTempsData
    {
        float T1, T2, T3, T4, T5;
    };

    struct ChronoData
    {
        uint8_t CHRSTATUS;
        float PCHRSETP[6];
        uint8_t PSTART[6][2];
        uint8_t PSTOP[6][2];
        uint8_t DM[7][3];
    };

    struct CountersData
    {
        uint16_t IGN;
        char POWERTIME[9];
        char HEATTIME[9];
        char SERVICETIME[9];
        char ONTIME[9];
        uint16_t OVERTMPERRORS, IGNERRORS;
        uint16_t PQT;
    };

    struct DPressData
    {
        uint16_t DP_TARGET;
        int16_t DP_PRESS;
    };

    struct FanData
    {
        uint16_t F1V, F2V, F1RPM;
        uint16_t F2L, F2LF;
        bool isF3SF4SValid;
        float F3S, F4S;
        bool isF3LF4LValid;
        uint16_t F3L, F4L;
    };

    struct IOData
    {
        uint8_t IN_I01, IN_I02, IN_I03, IN_I04;
        uint8_t OUT_O01, OUT_O02, OUT_O03, OUT_O04, OUT_O05, OUT_O06, OUT_O07;
    };

    struct ModelVersionData
    {
        uint16_t MOD, VER, CORE;
        char FWDATE[11];
    };

    struct PowerData
    {
        uint8_t PWR;
        float FDR;
    };

    struct SetPointData
    {
        float SETP;
        float SECO;
        uint8_t BECO;
    };

    struct StaticData
    {
        char SN[28];
        uint8_t SNCHK;
        int MBTYPE;
        uint16_t MOD, VER, CORE;
        char FWDATE[11];
        uint16_t FLUID;
        uint16_t SPLMIN, SPLMAX;
        uint8_t UICONFIG, HWTYPE, DSPTYPE, DSPFWVER;
        uint8_t CONFIG, PELLETTYPE;
        uint16_t PSENSTYPE;
        uint8_t PSENSLMAX, PSENSLTSH, PSENSLMIN;
        uint8_t MAINTPROBE, STOVETYPE, FAN2TYPE, FAN2MODE;
        uint8_t BLEMBMODE, BLEDSPMODE;
        uint8_t CHRONOTYPE, AUTONOMYTYPE, NOMINALPWR;
    };

    struct DateTimeData
    {
        char STOVE_DATETIME[20];
        uint8_t STOVE_WDAY;
    };

    struct StatusData
    {
        uint16_t STATUS, LSTATUS, FSTATUS;
    };

    struct SetPowerResult
    {
        uint8_t PWR;
        bool isF2LValid;
        uint16_t F2L;
        uint16_t FANLMINMAX[6];
    };

    struct SetRoomFanResult
    {
        bool isPWRValid;
        uint8_t PWR;
        uint16_t F2L, F2LF;
    };

    struct SetSilentModeResult
    {
        uint8_t SLNT;
        uint8_t PWR;
        uint16_t F2L, F2LF;
        bool isF3LF4LValid;
        uint16_t F3L, F4L;
    };

    CommandResult initialize();
    // port: the stream connected to the stove bus, already opened by the application at BAUDRATE, 8N1
    CommandResult initialize(Stream &port);
    bool isInitialized() { return _isInitialized; };
    LoopBack getLoopBack() { return _link.loopBack(); };

    CommandResult getAllHiddenParameters(uint16_t (*hiddenParams)[0x6F]);
    CommandResult getAllParameters(uint8_t (*params)[0x6A]);
    CommandResult getAllStatus(bool refreshStatus, AllStatusData &out);
    CommandResult getAllTemps(AllTempsData &out);
    CommandResult getChronoData(ChronoData &out);
    CommandResult getCounters(CountersData &out);
    CommandResult getDateTime(DateTimeData &out);
    CommandResult getDPressData(DPressData &out);
    CommandResult getFanData(FanData &out);
    CommandResult getHiddenParameter(uint8_t hParamNumber, uint16_t *hParamValue);
    CommandResult getIO(IOData &out);
    CommandResult getModelVersion(ModelVersionData &out);
    CommandResult getParameter(uint8_t paramNumber, uint8_t *paramValue);
    CommandResult getPelletQtUsed(uint16_t *PQT);
    CommandResult getPower(PowerData &out);
    CommandResult getSetPoint(SetPointData &out);
    CommandResult getSN(char (*SN)[28]);
    CommandResult getStaticData(StaticData &out);
    CommandResult getStatus(StatusData &out);
    CommandResult readData(uint16_t addrToRead, bool wordMode, uint16_t *ADDR_DATA);

    CommandResult setChronoDay(uint8_t dayNumber, uint8_t memoryNumber, uint8_t programNumber);
    CommandResult setChronoPrg(uint8_t programNumber, uint8_t setPoint, uint8_t startHour, uint8_t startMinute, uint8_t stophour, uint8_t stopMinute);
    CommandResult setChronoSetpoint(uint8_t programNumber, uint8_t setPoint);
    CommandResult setChronoStartHH(uint8_t programNumber, uint8_t startHour);
    CommandResult setChronoStartMM(uint8_t programNumber, uint8_t startMinute);
    CommandResult setChronoStatus(bool chronoStatus, uint8_t *CHRSTATUSResult = nullptr);
    CommandResult setChronoStopHH(uint8_t programNumber, uint8_t stopHour);
    CommandResult setChronoStopMM(uint8_t programNumber, uint8_t stopMinute);
    CommandResult setDateTime(uint16_t year, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute, uint8_t second, DateTimeData *result = nullptr);
    CommandResult setHiddenParameter(uint8_t hParamNumber, uint16_t hParamValue);
    CommandResult setParameter(uint8_t paramNumber, uint8_t paramValue);
    CommandResult setPower(uint8_t powerLevel, SetPowerResult *result = nullptr);
    CommandResult setPowerDown(SetPowerResult *result = nullptr);
    CommandResult setPowerUp(SetPowerResult *result = nullptr);
    CommandResult setRoomFan(uint8_t roomFanSpeed, SetRoomFanResult *result = nullptr);
    CommandResult setRoomFan3(uint8_t roomFan3Speed, uint16_t *F3LResult = nullptr);
    CommandResult setRoomFan4(uint8_t roomFan4Speed, uint16_t *F4LResult = nullptr);
    CommandResult setRoomFanDown(SetRoomFanResult *result = nullptr);
    CommandResult setRoomFanUp(SetRoomFanResult *result = nullptr);
    CommandResult setSetpoint(uint8_t setPoint, float *SETPResult = nullptr);
    CommandResult setSetpoint(float setPoint, float *SETPResult = nullptr);
    CommandResult setSetPointDown(float *SETPResult = nullptr);
    CommandResult setSetPointFan3(uint8_t setPoint, float *F3SResult = nullptr);
    CommandResult setSetPointFan4(uint8_t setPoint, float *F4SResult = nullptr);
    CommandResult setSetPointUp(float *SETPResult = nullptr);
    CommandResult setSilentMode(uint8_t silentMode, SetSilentModeResult *result = nullptr);
    CommandResult switchOff(StatusData *result = nullptr);
    CommandResult switchOn(StatusData *result = nullptr);
    CommandResult writeData(uint16_t addrToWrite, uint16_t data, bool wordMode) __attribute__((warning("/!\\ writeData is a dangerous function and may arm your stove if not used carefully /!\\")));
    Palazzetti();
};

#endif
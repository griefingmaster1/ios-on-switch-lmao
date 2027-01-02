// SPDX-License-Identifier: BSD-2-Clause-Patent
// The Switch v1 (T210, no BPMP firmware): hekate's L4T launch leaves the EMC at 800 MHz and every rate it keeps
// trained. Boot-arg switch-emc-khz=<kHz> moves it to the table's row for that rate, or the one below, with hekate's
// own Minerva cell (drivers/TegraMinerva; TegraMinervaOverclock.h has the rows above 1600 MHz) before the fixed-rate
// setup reads the clock, so display memory admission and the GPU's latency allowances plan at the new rate; a row at
// 1066 MHz or more then gets the cell's periodic training every 100 ms (and its over-temperature refresh every second)
// on this work loop, as hekate's GUI runs them. Off unless asked while it is new.
#if SWITCH_BOARD_ICOSA

unsigned SwitchEMC::raiseIcosaEmc(unsigned now)
{
    unsigned want = 0;
    if (!PE_parse_boot_argn("switch-emc-khz", &want, sizeof(want)) || !want)
        return now;
    char why[192] = "", rows[96] = "";
    const int err = tegra_minerva_switch(now, want, why, sizeof(why), rows, sizeof(rows));
    const unsigned after = carEmcKhz();
    // Also in the power journal (Switch/power.log on the card), which needs no Mac to read.
    if (err) {
        IOLog("SwitchEMC: Minerva: EMC stays at %u kHz: %s (%d); hekate's table: %s MHz\n", after, why, err,
              rows[0] ? rows : "none");
        switch_power_journal("SwitchEMC: Minerva: EMC stays at %u kHz: %s (%d)", after, why, err);
    } else {
        IOLog("SwitchEMC: Minerva: EMC %u -> %u kHz (cell row %u kHz, %s); hekate's table: %s MHz\n", now, after,
              tegra_minerva_rate(), switchclk::emcSourceName(switchclk::readEmc(car).source), rows);
        switch_power_journal("SwitchEMC: Minerva: EMC %u -> %u kHz (%s); table %s MHz", now, after,
                             switchclk::emcSourceName(switchclk::readEmc(car).source), rows);
        if (why[0]) {
            IOLog("SwitchEMC: Minerva: not the %u kHz asked: %s\n", want, why);
            switch_power_journal("SwitchEMC: Minerva: not the %u kHz asked: %s", want, why);
        }
    }
    return after;
}

void SwitchEMC::minervaFired(OSObject *owner, IOTimerEventSource *timer)
{
    auto *self = static_cast<SwitchEMC *>(owner);
    const unsigned held = tegra_minerva_rate();
    const unsigned now = self->carEmcKhz();
    // A clock the cell did not set (SC7's warm boot restores the boot chain's) has no row the cell trains: stop.
    if (!held || now + held / 100u < held || now > held + held / 100u) {
        IOLog("SwitchEMC: Minerva: periodic training stopped: the EMC runs %u kHz, the cell holds %u kHz\n", now, held);
        switch_power_journal("SwitchEMC: Minerva: periodic training stopped: EMC %u kHz, cell %u kHz", now, held);
        return;
    }
    tegra_minerva_tick();
    timer->setTimeoutMS(kMinervaTrainMS);
}

void SwitchEMC::startMinervaTraining()
{
    if (tegra_minerva_rate() < kMinervaTrainFromKhz)
        return;
    minervaTimer = IOTimerEventSource::timerEventSource(this, &SwitchEMC::minervaFired);
    if (!minervaTimer || loop->addEventSource(minervaTimer) != kIOReturnSuccess) {
        IOLog("SwitchEMC: Minerva: no timer for periodic training: EMC at %u kHz without it\n", carEmcKhz());
        return;
    }
    minervaTimer->setTimeoutMS(kMinervaTrainMS);
}

namespace {
int moveForSc7(bool entering, char *line, size_t size)
{
    static volatile uint8_t *gCar;
    volatile uint8_t *const car = mapEmcMmio(&gCar, switchclk::kCarPA, 0x1000);
    if (!car) {
        snprintf(line, size, "the CAR is not mapped");
        return -12;
    }
    const unsigned before = switchclk::readEmc(car).kHz;
    char why[128] = "";
    int err = entering ? tegra_minerva_sc7_enter(before, why, sizeof(why))
                       : tegra_minerva_sc7_leave(before, why, sizeof(why));
    // The cell reports a change its clock handshake refused as done, so the CAR decides.
    const unsigned after = switchclk::readEmc(car).kHz;
    if (!err && entering && !tegra_minerva_at_sc7_rate(after)) {
        snprintf(why, sizeof(why), "the clock did not reach %u kHz", TEGRA_MINERVA_SC7_KHZ);
        err = -5;
    }
    if (err)
        snprintf(line, size, "EMC %u -> %u kHz: %s (%d)", before, after, why, err);
    else
        snprintf(line, size, "EMC %u -> %u kHz", before, after);
    return err;
}
}  // namespace

// The training timer runs until the rate leaves the row it trains, not from the governor's pause: Shut Down pauses too
// and keeps the rate.
IOReturn SwitchEMC::sc7RateAction(OSObject *owner, void *entering, void *line, void *size, void *result)
{
    auto *self = static_cast<SwitchEMC *>(owner);
    const bool enter = *static_cast<const bool *>(entering);
    if (enter && self->minervaTimer)
        self->minervaTimer->cancelTimeout();
    const int err = moveForSc7(enter, static_cast<char *>(line), *static_cast<const size_t *>(size));
    if ((!enter || err) && self->minervaTimer && tegra_minerva_rate() >= kMinervaTrainFromKhz)
        self->minervaTimer->setTimeoutMS(kMinervaTrainMS);
    *static_cast<int *>(result) = err;
    return kIOReturnSuccess;
}

int SwitchEMC::sc7Rate(bool entering, char *line, size_t size)
{
    int err = -5;
    loop->runAction(&SwitchEMC::sc7RateAction, this, &entering, line, &size, &err);
    return err;
}

namespace {
// Without switch-emc-khz no SwitchEMC runs and the EMC is at hekate's 800 MHz: nothing else touches the cell.
int sc7Rate(bool entering, char *line, size_t size)
{
    if (SwitchEMC *emc = __atomic_load_n(&gEMC, __ATOMIC_ACQUIRE))
        return emc->sc7Rate(entering, line, size);
    return moveForSc7(entering, line, size);
}
}  // namespace

#endif

// Copyright (c) 2014-2016 Sungeun K. Jeon for Gnea Research LLC
// Copyright (c) 2018 -	Bart Dring
// Use of this source code is governed by a GPLv3 license that can be found in the LICENSE file.

#pragma once

#include "Configuration/HandlerBase.h"
#include "Configuration/Configurable.h"

#include <cstdint>

// Which input a probe move watches. Both (the default) is stock behaviour;
// $Probe/Next picks one for the next probe move only.
enum class ProbeInput : uint8_t { Both, Probe, Toolsetter };

class Probe : public Configuration::Configurable {
    // Inverts the probe pin state depending on user settings and probing cycle mode.
    bool _away = false;

    // Set by $Probe/Next, taken by the next probe cycle, cleared by reset and alarm.
    ProbeInput _armed = ProbeInput::Both;
    // What get_state() reads: _armed during a probe cycle, Both at every other
    // time, so jogs, probe_hard_limit and atc_manual's setter touch never see a
    // selection.
    ProbeInput _active = ProbeInput::Both;
    // The inputs that were on when the probe position was taken: bit 0 the
    // probe, bit 1 the toolsetter. Cleared when a cycle begins.
    uint8_t _tripInputs = 0;

    class ProbeEventPin : public EventPin {
    public:
        ProbeEventPin(const char* legend);

        // Differs from the EventPin version by sending the event on either edge
        void trigger(bool active) override {
            InputPin::trigger(active);
            protocol_send_event(_event, this);
        }
    };

    ProbeEventPin _probePin;
    ProbeEventPin _toolsetterPin;

public:
    bool _hard_stop        = false;
    bool _probe_hard_limit = false;
    // Configurable
    bool _check_mode_start = true;
    // _check_mode_start configures the position after a probing cycle
    // during check mode. false sets the position to the probe target,
    // true sets the position to the start position.

    Probe() : _probePin("Probe"), _toolsetterPin("Toolsetter") {}

    // Configurable
    bool exists() { return _probePin.defined() || _toolsetterPin.defined(); }

    void init();

    // setup probing direction G38.2 vs. G38.4
    void set_direction(bool away);

    // Returns probe pin state. Triggered = true. Called by gcode parser and probe state monitor.
    bool get_state();

    // Returns true if the probe pin is tripped, depending on the direction (away or not)
    bool tripped();

    // $Probe/Next: false if that input isn't configured.
    bool arm(ProbeInput input);
    void disarm() { _armed = ProbeInput::Both; }
    ProbeInput armed() const { return _armed; }
    static const char* inputName(ProbeInput input);

    // Called by mc_probe_cycle around every probe cycle, on every return path.
    void begin_cycle();
    void end_cycle() { _active = ProbeInput::Both; }

    // Called with the probe position: which inputs were on.
    void latch_inputs();
    // "", "P", "T" or "PT", for the [PRB:] report.
    const char* trip_inputs_string() const;

    ProbeEventPin& probePin() { return _probePin; }
    ProbeEventPin& toolsetterPin() { return _toolsetterPin; }

    // Configuration handlers.
    void validate() override;
    void group(Configuration::HandlerBase& handler) override;

    ~Probe() = default;
};

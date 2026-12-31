// StutterRunner — 4-channel stutter effect by SquirrelSynths (Dec 31, 2026)
// Each channel: IN, ON switch, RATE/DIV knob, MIX knob, OUT — all
// individually controllable. On each CLOCK edge, enabled channels grab a
// slice (clock period / division) and repeat it until the next clock.
// Without clock, slice length is free-running from the RATE knob.
// FREEZE holds the current slices indefinitely.
#include "plugin.hpp"
#include <vector>

struct StutterRunner : Module {
    enum ParamId {
        RATE_PARAM, MIX_PARAM = RATE_PARAM + 4, ON_PARAM = MIX_PARAM + 4,
        FREEZE_PARAM = ON_PARAM + 4, MASTER_MIX_PARAM, PARAMS_LEN
    };
    enum InputId { AUDIO_INPUT, CLOCK_INPUT = AUDIO_INPUT + 4, INPUTS_LEN };
    enum OutputId { AUDIO_OUTPUT, OUTPUTS_LEN = AUDIO_OUTPUT + 4 };
    enum LightId { ON_LIGHT, LIGHTS_LEN = ON_LIGHT + 4 };

    static const int BUF = 192000 * 2;  // 2s at 192k max
    struct Channel {
        std::vector<float> buf;
        int write = 0;
        double read = 0.0, sliceStart = 0.0, sliceLen = 4800.0;
        bool active = false;
        Channel() : buf(BUF, 0.f) {}
    };
    Channel ch[4];
    dsp::SchmittTrigger clockTrig;
    float sinceClock = 0.f, clockPeriod = 0.5f;
    bool prevFreeze = false;

    StutterRunner() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        for (int i = 0; i < 4; i++) {
            configParam(RATE_PARAM + i, 1.f, 32.f, 4.f,
                        string::f("Ch%d rate/division", i + 1));
            paramQuantities[RATE_PARAM + i]->snapEnabled = true;
            configParam(MIX_PARAM + i, 0.f, 1.f, 1.f,
                        string::f("Ch%d mix", i + 1), "%", 0.f, 100.f);
            configSwitch(ON_PARAM + i, 0.f, 1.f, 1.f,
                         string::f("Ch%d stutter on", i + 1), {"Off", "On"});
            configInput(AUDIO_INPUT + i, string::f("Ch%d audio", i + 1));
            configOutput(AUDIO_OUTPUT + i, string::f("Ch%d audio", i + 1));
        }
        configSwitch(FREEZE_PARAM, 0.f, 1.f, 0.f, "Freeze slices", {"Off", "On"});
        configParam(MASTER_MIX_PARAM, 0.f, 1.f, 1.f, "Master mix", "%", 0.f, 100.f);
        configInput(CLOCK_INPUT, "Clock");
    }

    void process(const ProcessArgs& args) override {
        sinceClock += args.sampleTime;
        bool clocked = inputs[CLOCK_INPUT].isConnected();
        bool edge = clockTrig.process(inputs[CLOCK_INPUT].getVoltage(), 0.1f, 2.f);
        if (edge) { clockPeriod = clamp(sinceClock, 0.02f, 4.f); sinceClock = 0.f; }
        bool freeze = params[FREEZE_PARAM].getValue() > 0.5f;
        float master = params[MASTER_MIX_PARAM].getValue();

        for (int i = 0; i < 4; i++) {
            Channel& c = ch[i];
            float in = inputs[AUDIO_INPUT + i].getVoltage();
            c.buf[c.write] = in;
            bool on = params[ON_PARAM + i].getValue() > 0.5f;
            float div = std::max(1.f, std::round(params[RATE_PARAM + i].getValue()));

            if (on && !freeze) {
                if (clocked && edge) {
                    c.sliceLen = std::max(64.0, (double)clockPeriod * args.sampleRate / div);
                    c.sliceStart = (double)c.write - c.sliceLen;
                    c.read = c.sliceStart;
                    c.active = true;
                } else if (!clocked) {
                    // Free-running: recapture when slice ends.
                    double want = args.sampleRate * 0.5 / div;  // 0.5s base
                    if (!c.active || std::fabs(want - c.sliceLen) > 1.0 ||
                        c.read >= c.sliceStart + c.sliceLen) {
                        c.sliceLen = std::max(64.0, want);
                        c.sliceStart = (double)c.write - c.sliceLen;
                        c.read = c.sliceStart;
                        c.active = true;
                    }
                }
            }
            float wet = in;
            if (on && c.active) {
                double r = c.read;
                while (r < 0) r += BUF;
                size_t idx = (size_t)r % BUF;
                size_t idx2 = (idx + 1) % BUF;
                float frac = (float)(r - std::floor(r));
                wet = c.buf[idx] * (1.f - frac) + c.buf[idx2] * frac;
                c.read += 1.0;
                if (c.read >= c.sliceStart + c.sliceLen)
                    c.read = c.sliceStart;
            }
            float mix = params[MIX_PARAM + i].getValue() * master;
            outputs[AUDIO_OUTPUT + i].setVoltage(
                clamp(in * (1.f - mix) + wet * mix, -12.f, 12.f));
            lights[ON_LIGHT + i].setBrightness(on && c.active ? 1.f : 0.f);
            c.write = (c.write + 1) % BUF;
        }
        prevFreeze = freeze;
    }
};

struct StutterRunnerWidget : ModuleWidget {
    StutterRunnerWidget(StutterRunner* module) {
        setModule(module);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/StutterRunner.svg")));
        addScrews(this);
        for (int i = 0; i < 4; i++) {
            float y = 118.f + i * 50.f;
            addInput(createInputCentered<PJ301MPort>(Vec(62, y), module, StutterRunner::AUDIO_INPUT + i));
            addParam(createParamCentered<CKSS>(Vec(102, y), module, StutterRunner::ON_PARAM + i));
            addChild(createLightCentered<SmallLight<GreenLight>>(Vec(102, y - 20), module, StutterRunner::ON_LIGHT + i));
            addParam(createParamCentered<RoundSmallBlackKnob>(Vec(150, y), module, StutterRunner::RATE_PARAM + i));
            addParam(createParamCentered<RoundSmallBlackKnob>(Vec(198, y), module, StutterRunner::MIX_PARAM + i));
            addOutput(createOutputCentered<PJ301MPort>(Vec(240, y), module, StutterRunner::AUDIO_OUTPUT + i));
        }
        addInput(createInputCentered<PJ301MPort>(Vec(70, 332), module, StutterRunner::CLOCK_INPUT));
        addParam(createParamCentered<CKSS>(Vec(140, 332), module, StutterRunner::FREEZE_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(Vec(210, 332), module, StutterRunner::MASTER_MIX_PARAM));
    }
};

Model* modelStutterRunner = createModel<StutterRunner, StutterRunnerWidget>("StutterRunner");

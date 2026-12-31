// ClockRunner — clock divider/multiplier by SquirrelSynths (v2.3.0)
// Divisions /2 /3 /4 /6 /8 /16 and multiplications x2 x3 x4 (period-tracked).
#include "plugin.hpp"

struct ClockRunner : Module {
    enum ParamId { WIDTH_PARAM, PARAMS_LEN };
    enum InputId { CLOCK_INPUT, RESET_INPUT, INPUTS_LEN };
    enum OutputId {
        DIV2_OUTPUT, DIV3_OUTPUT, DIV4_OUTPUT,
        DIV6_OUTPUT, DIV8_OUTPUT, DIV16_OUTPUT,
        MUL2_OUTPUT, MUL3_OUTPUT, MUL4_OUTPUT,
        OUTPUTS_LEN
    };
    enum LightId { CLOCK_LIGHT, LIGHTS_LEN };

    static const int DIVS[6];
    static const int MULS[3];
    dsp::SchmittTrigger clockTrigger, resetTrigger;
    dsp::PulseGenerator divPulse[6], mulPulse[3];
    long count = 0;
    float period = 0.5f, sinceClock = 0.f;
    float mulPhase[3] = {0.f, 0.f, 0.f};
    bool havePeriod = false;

    ClockRunner() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        configParam(WIDTH_PARAM, 0.01f, 0.9f, 0.25f, "Pulse width", "% of period", 0.f, 100.f);
        configInput(CLOCK_INPUT, "Clock");
        configInput(RESET_INPUT, "Reset");
        const char* dn[6] = {"Divide 2", "Divide 3", "Divide 4", "Divide 6", "Divide 8", "Divide 16"};
        for (int i = 0; i < 6; i++) configOutput(DIV2_OUTPUT + i, dn[i]);
        const char* mn[3] = {"Multiply 2", "Multiply 3", "Multiply 4"};
        for (int i = 0; i < 3; i++) configOutput(MUL2_OUTPUT + i, mn[i]);
    }

    void process(const ProcessArgs& args) override {
        float width = params[WIDTH_PARAM].getValue();
        sinceClock += args.sampleTime;
        if (resetTrigger.process(inputs[RESET_INPUT].getVoltage(), 0.1f, 2.f)) {
            count = -1;
            for (int i = 0; i < 3; i++) mulPhase[i] = 0.f;
        }
        if (clockTrigger.process(inputs[CLOCK_INPUT].getVoltage(), 0.1f, 2.f)) {
            if (sinceClock > 0.005f && sinceClock < 8.f) {
                period = havePeriod ? 0.5f * period + 0.5f * sinceClock : sinceClock;
                havePeriod = true;
            }
            sinceClock = 0.f;
            count++;
            for (int i = 0; i < 6; i++)
                if (count % DIVS[i] == 0)
                    divPulse[i].trigger(period * DIVS[i] * width);
            // Multipliers re-sync phase on every input edge; first pulse now.
            for (int i = 0; i < 3; i++) {
                mulPhase[i] = 0.f;
                mulPulse[i].trigger(period / MULS[i] * width);
            }
        }
        if (havePeriod) {
            for (int i = 0; i < 3; i++) {
                mulPhase[i] += args.sampleTime * MULS[i] / period;
                if (mulPhase[i] >= 1.f) {
                    mulPhase[i] -= 1.f;
                    // The pulse at phase 0 is the input edge itself (above).
                    if (sinceClock > period * 0.5f / MULS[i])
                        mulPulse[i].trigger(period / MULS[i] * width);
                }
            }
        }
        for (int i = 0; i < 6; i++)
            outputs[DIV2_OUTPUT + i].setVoltage(divPulse[i].process(args.sampleTime) ? 10.f : 0.f);
        for (int i = 0; i < 3; i++)
            outputs[MUL2_OUTPUT + i].setVoltage(mulPulse[i].process(args.sampleTime) ? 10.f : 0.f);
        lights[CLOCK_LIGHT].setBrightness(inputs[CLOCK_INPUT].getVoltage() > 2.f ? 1.f : 0.f);
    }
};
const int ClockRunner::DIVS[6] = {2, 3, 4, 6, 8, 16};
const int ClockRunner::MULS[3] = {2, 3, 4};

struct ClockRunnerWidget : ModuleWidget {
    ClockRunnerWidget(ClockRunner* module) {
        setModule(module);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/ClockRunner.svg")));
        addScrews(this);
        addInput(createInputCentered<PJ301MPort>(Vec(45, 115), module, ClockRunner::CLOCK_INPUT));
        addChild(createLightCentered<MediumLight<GreenLight>>(Vec(45, 142), module, ClockRunner::CLOCK_LIGHT));
        addInput(createInputCentered<PJ301MPort>(Vec(105, 115), module, ClockRunner::RESET_INPUT));
        addParam(createParamCentered<RoundBlackKnob>(Vec(165, 115), module, ClockRunner::WIDTH_PARAM));
        const float xs[3] = {45.f, 105.f, 165.f};
        for (int i = 0; i < 6; i++)
            addOutput(createOutputCentered<PJ301MPort>(
                Vec(xs[i % 3], i < 3 ? 205.f : 265.f), module, ClockRunner::DIV2_OUTPUT + i));
        for (int i = 0; i < 3; i++)
            addOutput(createOutputCentered<PJ301MPort>(
                Vec(xs[i], 332.f), module, ClockRunner::MUL2_OUTPUT + i));
    }
};

Model* modelClockRunner = createModel<ClockRunner, ClockRunnerWidget>("ClockRunner");

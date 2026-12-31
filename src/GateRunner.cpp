// GateRunner — 8-step gate sequencer by SquirrelSynths
// Keel laid December 30, 2026. Panel/knob fix December 31, 2026:
//  * ParamId enum previously overlapped step switches (0-7) with the four
//    knobs (1-4), so knobs and step toggles fought over the same params.
//  * Panel was 106px wide (not a whole number of HP); now 14HP = 210px.
#include "plugin.hpp"

struct GateRunner : Module {
    enum ParamId {
        STEP_PARAM,                       // 0..7
        LENGTH_PARAM = STEP_PARAM + 8,    // 8
        WIDTH_PARAM, SWING_PARAM, PROB_PARAM,
        PARAMS_LEN
    };
    enum InputId { CLOCK_INPUT, RESET_INPUT, INPUTS_LEN };
    enum OutputId { GATE_OUTPUT, STEP_OUTPUT, OUTPUTS_LEN };
    enum LightId { STEP_LIGHT, LIGHTS_LEN = STEP_LIGHT + 8 };

    dsp::SchmittTrigger clockTrigger, resetTrigger;
    int step = 7;  // first clock advances to step 0
    float gateTimer = 0.f, clockPeriod = 0.5f, sinceClock = 0.f;
    float pendingDelay = -1.f, pendingWidth = 0.f;
    bool gateOn = false;

    GateRunner() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        for (int i = 0; i < 8; i++)
            configSwitch(STEP_PARAM + i, 0.f, 1.f, i % 2 == 0 ? 1.f : 0.f,
                         string::f("Step %d", i + 1), {"Off", "On"});
        configParam(LENGTH_PARAM, 1.f, 8.f, 8.f, "Length", " steps");
        paramQuantities[LENGTH_PARAM]->snapEnabled = true;
        configParam(WIDTH_PARAM, 0.05f, 0.95f, 0.5f, "Gate width", "%", 0.f, 100.f);
        configParam(SWING_PARAM, 0.f, 0.5f, 0.f, "Swing", "%", 0.f, 100.f);
        configParam(PROB_PARAM, 0.f, 1.f, 1.f, "Probability", "%", 0.f, 100.f);
        configInput(CLOCK_INPUT, "Clock");
        configInput(RESET_INPUT, "Reset");
        configOutput(GATE_OUTPUT, "Gate");
        configOutput(STEP_OUTPUT, "Step CV");
    }

    void process(const ProcessArgs& args) override {
        int length = clamp((int)std::round(params[LENGTH_PARAM].getValue()), 1, 8);
        sinceClock += args.sampleTime;
        if (resetTrigger.process(inputs[RESET_INPUT].getVoltage(), 0.1f, 2.f))
            step = length - 1;  // next clock lands on step 1
        if (clockTrigger.process(inputs[CLOCK_INPUT].getVoltage(), 0.1f, 2.f)) {
            clockPeriod = clamp(sinceClock, 0.01f, 4.f);
            sinceClock = 0.f;
            step = (step + 1) % length;
            bool on = params[STEP_PARAM + step].getValue() > 0.5f;
            if (on && random::uniform() < params[PROB_PARAM].getValue()) {
                // Swing delays odd (off-beat) steps.
                float delay = (step % 2 == 1)
                    ? clockPeriod * params[SWING_PARAM].getValue() : 0.f;
                pendingDelay = delay;
                pendingWidth = clockPeriod * params[WIDTH_PARAM].getValue();
            }
        }
        if (pendingDelay >= 0.f) {
            pendingDelay -= args.sampleTime;
            if (pendingDelay < 0.f) { gateOn = true; gateTimer = pendingWidth; }
        }
        if (gateTimer > 0.f) gateTimer -= args.sampleTime; else gateOn = false;
        outputs[GATE_OUTPUT].setVoltage(gateOn ? 10.f : 0.f);
        outputs[STEP_OUTPUT].setVoltage(step / 12.f);
        for (int i = 0; i < 8; i++)
            lights[STEP_LIGHT + i].setBrightness(i == step ? 1.f : 0.f);
    }
};

struct GateRunnerWidget : ModuleWidget {
    GateRunnerWidget(GateRunner* module) {
        setModule(module);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/GateRunner.svg")));
        addScrews(this);
        for (int i = 0; i < 8; i++) {
            float x = 25.f + i * 23.f;
            addChild(createLightCentered<MediumLight<GreenLight>>(Vec(x, 160), module, GateRunner::STEP_LIGHT + i));
            addParam(createParamCentered<CKSS>(Vec(x, 183), module, GateRunner::STEP_PARAM + i));
        }
        addParam(createParamCentered<RoundBlackKnob>(Vec(35, 252), module, GateRunner::LENGTH_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(Vec(80, 252), module, GateRunner::WIDTH_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(Vec(125, 252), module, GateRunner::SWING_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(Vec(170, 252), module, GateRunner::PROB_PARAM));
        addInput(createInputCentered<PJ301MPort>(Vec(30, 318), module, GateRunner::CLOCK_INPUT));
        addInput(createInputCentered<PJ301MPort>(Vec(75, 318), module, GateRunner::RESET_INPUT));
        addOutput(createOutputCentered<PJ301MPort>(Vec(120, 318), module, GateRunner::GATE_OUTPUT));
        addOutput(createOutputCentered<PJ301MPort>(Vec(165, 318), module, GateRunner::STEP_OUTPUT));
    }
};

Model* modelGateRunner = createModel<GateRunner, GateRunnerWidget>("GateRunner");

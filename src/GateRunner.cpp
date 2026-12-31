// GateRunner — 8-step gate sequencer by SquirrelSynths
// Keel laid December 30, 2026.
#include "plugin.hpp"

struct GateRunner : Module {
    enum ParamId { STEP_PARAM, LENGTH_PARAM, WIDTH_PARAM, SWING_PARAM, PROB_PARAM, PARAMS_LEN = STEP_PARAM + 8 };
    enum InputId { CLOCK_INPUT, RESET_INPUT, INPUTS_LEN };
    enum OutputId { GATE_OUTPUT, STEP_OUTPUT, OUTPUTS_LEN };
    enum LightId { STEP_LIGHT, LIGHTS_LEN = STEP_LIGHT + 8 };

    dsp::SchmittTrigger clockTrigger, resetTrigger;
    int step = 0;
    float gateTimer = 0.f, clockPeriod = 0.5f, sinceClock = 0.f;
    bool gateOn = false;

    GateRunner() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        for (int i = 0; i < 8; i++)
            configSwitch(STEP_PARAM + i, 0.f, 1.f, i % 2 == 0 ? 1.f : 0.f, string::f("Step %d", i + 1), {"Off", "On"});
        configParam(LENGTH_PARAM, 1.f, 8.f, 8.f, "Length");
        configParam(WIDTH_PARAM, 0.05f, 0.95f, 0.5f, "Gate width");
        configParam(SWING_PARAM, 0.f, 0.5f, 0.f, "Swing");
        configParam(PROB_PARAM, 0.f, 1.f, 1.f, "Probability");
        configInput(CLOCK_INPUT, "Clock");
        configInput(RESET_INPUT, "Reset");
        configOutput(GATE_OUTPUT, "Gate");
        configOutput(STEP_OUTPUT, "Step CV");
    }

    void process(const ProcessArgs& args) override {
        int length = clamp((int)std::round(params[LENGTH_PARAM].getValue()), 1, 8);
        sinceClock += args.sampleTime;
        if (resetTrigger.process(inputs[RESET_INPUT].getVoltage(), 0.1f, 2.f)) step = 0;
        if (clockTrigger.process(inputs[CLOCK_INPUT].getVoltage(), 0.1f, 2.f)) {
            clockPeriod = clamp(sinceClock, 0.01f, 4.f);
            sinceClock = 0.f;
            step = (step + 1) % length;
            bool on = params[STEP_PARAM + step].getValue() > 0.5f;
            if (on && random::uniform() < params[PROB_PARAM].getValue()) {
                gateOn = true;
                gateTimer = clockPeriod * params[WIDTH_PARAM].getValue();
            }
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
        addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
        addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
        addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
        addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
        for (int i = 0; i < 8; i++) {
            float x = 18.f + (i % 4) * 28.f, y = 185.f + (i / 4) * 42.f;
            addParam(createParamCentered<CKSS>(Vec(x, y), module, GateRunner::STEP_PARAM + i));
            addChild(createLightCentered<MediumLight<GreenLight>>(Vec(x, y - 18.f), module, GateRunner::STEP_LIGHT + i));
        }
        addParam(createParamCentered<RoundBlackKnob>(Vec(32, 262), module, GateRunner::LENGTH_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(Vec(74, 262), module, GateRunner::WIDTH_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(Vec(32, 300), module, GateRunner::SWING_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(Vec(74, 300), module, GateRunner::PROB_PARAM));
        addInput(createInputCentered<PJ301MPort>(Vec(20, 338), module, GateRunner::CLOCK_INPUT));
        addInput(createInputCentered<PJ301MPort>(Vec(48, 338), module, GateRunner::RESET_INPUT));
        addOutput(createOutputCentered<PJ301MPort>(Vec(76, 338), module, GateRunner::GATE_OUTPUT));
        addOutput(createOutputCentered<PJ301MPort>(Vec(96, 338), module, GateRunner::STEP_OUTPUT));
    }
};

Model* modelGateRunner = createModel<GateRunner, GateRunnerWidget>("GateRunner");

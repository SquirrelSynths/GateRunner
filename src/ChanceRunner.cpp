// ChanceRunner — probabilistic gate + random CV by SquirrelSynths (v2.3.0)
#include "plugin.hpp"

struct ChanceRunner : Module {
    enum ParamId { PROB_PARAM, RANGE_PARAM, PARAMS_LEN };
    enum InputId { CLOCK_INPUT, PROB_CV_INPUT, INPUTS_LEN };
    enum OutputId { GATE_OUTPUT, NOT_OUTPUT, RAND_OUTPUT, OUTPUTS_LEN };
    enum LightId { HIT_LIGHT, LIGHTS_LEN };

    dsp::SchmittTrigger clockTrigger;
    bool hit = false, gateHigh = false;
    float randCv = 0.f;

    ChanceRunner() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        configParam(PROB_PARAM, 0.f, 1.f, 0.5f, "Probability", "%", 0.f, 100.f);
        configSwitch(RANGE_PARAM, 0.f, 1.f, 0.f, "Random CV range", {"0 to +10V", "-5 to +5V"});
        configInput(CLOCK_INPUT, "Clock / gate in");
        configInput(PROB_CV_INPUT, "Probability CV");
        configOutput(GATE_OUTPUT, "Gate (probability pass)");
        configOutput(NOT_OUTPUT, "Gate (probability fail)");
        configOutput(RAND_OUTPUT, "Random CV (sampled on clock)");
    }

    void process(const ProcessArgs& args) override {
        (void)args;
        float clk = inputs[CLOCK_INPUT].getVoltage();
        if (clockTrigger.process(clk, 0.1f, 2.f)) {
            float p = clamp(params[PROB_PARAM].getValue()
                            + inputs[PROB_CV_INPUT].getVoltage() * 0.1f, 0.f, 1.f);
            hit = random::uniform() < p;
            randCv = random::uniform();
        }
        gateHigh = clk > 2.f;
        outputs[GATE_OUTPUT].setVoltage(gateHigh && hit ? 10.f : 0.f);
        outputs[NOT_OUTPUT].setVoltage(gateHigh && !hit ? 10.f : 0.f);
        outputs[RAND_OUTPUT].setVoltage(params[RANGE_PARAM].getValue() > 0.5f
                                        ? randCv * 10.f - 5.f : randCv * 10.f);
        lights[HIT_LIGHT].setBrightness(gateHigh && hit ? 1.f : 0.f);
    }
};

struct ChanceRunnerWidget : ModuleWidget {
    ChanceRunnerWidget(ChanceRunner* module) {
        setModule(module);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/ChanceRunner.svg")));
        addScrews(this);
        addInput(createInputCentered<PJ301MPort>(Vec(45, 125), module, ChanceRunner::CLOCK_INPUT));
        addChild(createLightCentered<MediumLight<GreenLight>>(Vec(45, 155), module, ChanceRunner::HIT_LIGHT));
        addParam(createParamCentered<RoundLargeBlackKnob>(Vec(125, 125), module, ChanceRunner::PROB_PARAM));
        addInput(createInputCentered<PJ301MPort>(Vec(45, 215), module, ChanceRunner::PROB_CV_INPUT));
        addParam(createParamCentered<CKSS>(Vec(125, 215), module, ChanceRunner::RANGE_PARAM));
        addOutput(createOutputCentered<PJ301MPort>(Vec(38, 330), module, ChanceRunner::GATE_OUTPUT));
        addOutput(createOutputCentered<PJ301MPort>(Vec(90, 330), module, ChanceRunner::NOT_OUTPUT));
        addOutput(createOutputCentered<PJ301MPort>(Vec(142, 330), module, ChanceRunner::RAND_OUTPUT));
    }
};

Model* modelChanceRunner = createModel<ChanceRunner, ChanceRunnerWidget>("ChanceRunner");

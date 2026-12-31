// MixRunner — 4-channel utility mixer / attenuverter by SquirrelSynths (v2.3.0)
#include "plugin.hpp"

struct MixRunner : Module {
    enum ParamId {
        LEVEL_PARAM,                       // 0..3 attenuverters
        MUTE_PARAM = LEVEL_PARAM + 4,      // 4..7
        MASTER_PARAM = MUTE_PARAM + 4,     // 8
        PARAMS_LEN
    };
    enum InputId { AUDIO_INPUT, INPUTS_LEN = AUDIO_INPUT + 4 };
    enum OutputId { SUM_OUTPUT, INV_OUTPUT, OUTPUTS_LEN };
    enum LightId { CH_LIGHT, LIGHTS_LEN = CH_LIGHT + 4 };

    float env[4] = {0.f, 0.f, 0.f, 0.f};

    MixRunner() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        for (int i = 0; i < 4; i++) {
            configParam(LEVEL_PARAM + i, -1.f, 1.f, i == 0 ? 0.8f : 0.f,
                        string::f("Channel %d level (attenuverter)", i + 1), "%", 0.f, 100.f);
            configSwitch(MUTE_PARAM + i, 0.f, 1.f, 1.f,
                         string::f("Channel %d", i + 1), {"Muted", "On"});
            configInput(AUDIO_INPUT + i, string::f("Channel %d", i + 1));
        }
        configParam(MASTER_PARAM, 0.f, 1.5f, 1.f, "Master level", "%", 0.f, 100.f);
        configOutput(SUM_OUTPUT, "Mix out");
        configOutput(INV_OUTPUT, "Mix out (inverted)");
    }

    void process(const ProcessArgs& args) override {
        float sum = 0.f;
        for (int i = 0; i < 4; i++) {
            float v = inputs[AUDIO_INPUT + i].getVoltage()
                    * params[LEVEL_PARAM + i].getValue()
                    * (params[MUTE_PARAM + i].getValue() > 0.5f ? 1.f : 0.f);
            sum += v;
            float a = std::fabs(v) * 0.2f;
            env[i] += (a - env[i]) * clamp(args.sampleTime * 30.f, 0.f, 1.f);
            lights[CH_LIGHT + i].setBrightness(clamp(env[i], 0.f, 1.f));
        }
        sum = clamp(sum * params[MASTER_PARAM].getValue(), -12.f, 12.f);
        outputs[SUM_OUTPUT].setVoltage(sum);
        outputs[INV_OUTPUT].setVoltage(-sum);
    }
};

struct MixRunnerWidget : ModuleWidget {
    MixRunnerWidget(MixRunner* module) {
        setModule(module);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/MixRunner.svg")));
        addScrews(this);
        for (int i = 0; i < 4; i++) {
            float y = 118.f + i * 50.f;
            addInput(createInputCentered<PJ301MPort>(Vec(62, y), module, MixRunner::AUDIO_INPUT + i));
            addParam(createParamCentered<RoundBlackKnob>(Vec(125, y), module, MixRunner::LEVEL_PARAM + i));
            addParam(createParamCentered<CKSS>(Vec(182, y), module, MixRunner::MUTE_PARAM + i));
            addChild(createLightCentered<SmallLight<GreenLight>>(Vec(212, y), module, MixRunner::CH_LIGHT + i));
        }
        addOutput(createOutputCentered<PJ301MPort>(Vec(62, 332), module, MixRunner::SUM_OUTPUT));
        addOutput(createOutputCentered<PJ301MPort>(Vec(125, 332), module, MixRunner::INV_OUTPUT));
        addParam(createParamCentered<RoundBlackKnob>(Vec(195, 332), module, MixRunner::MASTER_PARAM));
    }
};

Model* modelMixRunner = createModel<MixRunner, MixRunnerWidget>("MixRunner");

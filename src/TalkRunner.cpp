// TalkRunner — talkbox / vocoder by SquirrelSynths (v2.3.0)
// The mic (modulator) is analysed by a 10-band filter bank; each band's
// envelope shapes the same band of the carrier, so the carrier "talks"
// with the mic's formants. FORMANT shifts the envelope-to-band mapping.
#include "plugin.hpp"

struct TalkRunner : Module {
    enum ParamId { SENS_PARAM, FORMANT_PARAM, MIX_PARAM, LEVEL_PARAM, PARAMS_LEN };
    enum InputId { CARRIER_INPUT, MIC_INPUT, INPUTS_LEN };
    enum OutputId { OUT_OUTPUT, THRU_OUTPUT, ENV_OUTPUT, OUTPUTS_LEN };
    enum LightId { MIC_LIGHT, CARRIER_LIGHT, LIGHTS_LEN };

    static const int BANDS = 10;
    struct Biquad {
        float b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        float x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        void bandpass(float freq, float q, float sr) {
            float w = 2.f * (float)M_PI * freq / sr;
            float alpha = std::sin(w) / (2.f * q);
            float a0 = 1.f + alpha;
            b0 = alpha / a0; b1 = 0.f; b2 = -alpha / a0;
            a1 = -2.f * std::cos(w) / a0; a2 = (1.f - alpha) / a0;
        }
        float process(float x) {
            float y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
            x2 = x1; x1 = x; y2 = y1; y1 = y;
            return y;
        }
    };

    Biquad micFilter[BANDS], carrierFilter[BANDS];
    float bandEnv[BANDS] = {};
    float micEnv = 0.f, carrierEnv = 0.f;
    float lastSr = 0.f;

    TalkRunner() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        configParam(SENS_PARAM, 0.f, 4.f, 1.f, "Mic sensitivity", "x");
        configParam(FORMANT_PARAM, -3.f, 3.f, 0.f, "Formant shift", " bands");
        configParam(MIX_PARAM, 0.f, 1.f, 1.f, "Mix (dry carrier / talkbox)", "%", 0.f, 100.f);
        configParam(LEVEL_PARAM, 0.f, 1.5f, 1.f, "Output level", "%", 0.f, 100.f);
        configInput(CARRIER_INPUT, "Carrier (synth / guitar)");
        configInput(MIC_INPUT, "Mic (voice modulator)");
        configOutput(OUT_OUTPUT, "Talkbox out");
        configOutput(THRU_OUTPUT, "Carrier thru");
        configOutput(ENV_OUTPUT, "Mic envelope CV");
    }

    void setupFilters(float sr) {
        // Log-spaced 120 Hz .. 7.5 kHz, Q chosen for gentle overlap.
        for (int i = 0; i < BANDS; i++) {
            float f = 120.f * std::pow(7500.f / 120.f, i / (float)(BANDS - 1));
            micFilter[i].bandpass(f, 3.5f, sr);
            carrierFilter[i].bandpass(f, 3.5f, sr);
        }
        lastSr = sr;
    }

    void process(const ProcessArgs& args) override {
        if (args.sampleRate != lastSr) setupFilters(args.sampleRate);
        float carrier = inputs[CARRIER_INPUT].getVoltage();
        float mic = inputs[MIC_INPUT].getVoltage() * params[SENS_PARAM].getValue();
        float attack = clamp(args.sampleTime * 400.f, 0.f, 1.f);
        float release = clamp(args.sampleTime * 25.f, 0.f, 1.f);

        float carrierBands[BANDS];
        for (int i = 0; i < BANDS; i++) {
            float m = std::fabs(micFilter[i].process(mic)) * 0.2f;
            bandEnv[i] += (m - bandEnv[i]) * (m > bandEnv[i] ? attack : release);
            carrierBands[i] = carrierFilter[i].process(carrier);
        }
        // Formant shift: band i of the carrier is driven by the mic
        // envelope from band (i - shift), linearly interpolated.
        float shift = params[FORMANT_PARAM].getValue();
        float wet = 0.f;
        for (int i = 0; i < BANDS; i++) {
            float src = clamp(i - shift, 0.f, (float)(BANDS - 1));
            int lo = (int)std::floor(src);
            int hi = std::min(lo + 1, BANDS - 1);
            float env = bandEnv[lo] + (bandEnv[hi] - bandEnv[lo]) * (src - lo);
            wet += carrierBands[i] * clamp(env * 2.5f, 0.f, 1.5f);
        }
        wet *= 0.55f;  // bank summing compensation
        float mix = params[MIX_PARAM].getValue();
        float out = (carrier * (1.f - mix) + wet * mix) * params[LEVEL_PARAM].getValue();
        outputs[OUT_OUTPUT].setVoltage(clamp(out, -12.f, 12.f));
        outputs[THRU_OUTPUT].setVoltage(carrier);
        float mAbs = std::fabs(mic) * 0.2f;
        micEnv += (mAbs - micEnv) * (mAbs > micEnv ? attack : release);
        float cAbs = std::fabs(carrier) * 0.2f;
        carrierEnv += (cAbs - carrierEnv) * (cAbs > carrierEnv ? attack : release);
        outputs[ENV_OUTPUT].setVoltage(clamp(micEnv, 0.f, 1.f) * 10.f);
        lights[MIC_LIGHT].setBrightness(clamp(micEnv, 0.f, 1.f));
        lights[CARRIER_LIGHT].setBrightness(clamp(carrierEnv, 0.f, 1.f));
    }
};

struct TalkRunnerWidget : ModuleWidget {
    TalkRunnerWidget(TalkRunner* module) {
        setModule(module);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/TalkRunner.svg")));
        addScrews(this);
        addInput(createInputCentered<PJ301MPort>(Vec(60, 135), module, TalkRunner::CARRIER_INPUT));
        addInput(createInputCentered<PJ301MPort>(Vec(150, 135), module, TalkRunner::MIC_INPUT));
        addOutput(createOutputCentered<PJ301MPort>(Vec(240, 135), module, TalkRunner::OUT_OUTPUT));
        addChild(createLightCentered<MediumLight<GreenLight>>(Vec(60, 168), module, TalkRunner::CARRIER_LIGHT));
        addChild(createLightCentered<MediumLight<RedLight>>(Vec(150, 168), module, TalkRunner::MIC_LIGHT));
        addParam(createParamCentered<RoundLargeBlackKnob>(Vec(45, 245), module, TalkRunner::SENS_PARAM));
        addParam(createParamCentered<RoundLargeBlackKnob>(Vec(115, 245), module, TalkRunner::FORMANT_PARAM));
        addParam(createParamCentered<RoundLargeBlackKnob>(Vec(185, 245), module, TalkRunner::MIX_PARAM));
        addParam(createParamCentered<RoundLargeBlackKnob>(Vec(255, 245), module, TalkRunner::LEVEL_PARAM));
        addOutput(createOutputCentered<PJ301MPort>(Vec(60, 330), module, TalkRunner::THRU_OUTPUT));
        addOutput(createOutputCentered<PJ301MPort>(Vec(150, 330), module, TalkRunner::ENV_OUTPUT));
    }
};

Model* modelTalkRunner = createModel<TalkRunner, TalkRunnerWidget>("TalkRunner");

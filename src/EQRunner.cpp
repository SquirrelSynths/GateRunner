// EQRunner — 40-band stereo graphic EQ by SquirrelSynths
// 40 peaking biquads per channel, log-spaced 20 Hz - 20 kHz, +/-12 dB each.
#include "plugin.hpp"

static float bandFreq(int i) {
    // 20 Hz .. 20 kHz, geometric spacing across 40 bands
    return 20.f * std::pow(1000.f, i / 39.f);
}

struct EQRunner : Module {
    enum ParamId {
        BAND_PARAM,                          // 0..39
        MASTER_PARAM = BAND_PARAM + 40,      // 40
        BYPASS_PARAM,
        PARAMS_LEN
    };
    enum InputId { IN_L_INPUT, IN_R_INPUT, INPUTS_LEN };
    enum OutputId { OUT_L_OUTPUT, OUT_R_OUTPUT, OUTPUTS_LEN };
    enum LightId { LIGHTS_LEN };

    dsp::BiquadFilter filters[2][40];
    float lastGain[40];
    float lastSampleRate = 0.f;
    int coeffDivider = 0;

    EQRunner() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        for (int i = 0; i < 40; i++) {
            float f = bandFreq(i);
            std::string name = (f < 1000.f)
                ? string::f("%.0f Hz", f)
                : string::f("%.2f kHz", f / 1000.f);
            configParam(BAND_PARAM + i, -12.f, 12.f, 0.f, name, " dB");
            lastGain[i] = 999.f;  // force coefficient update
        }
        configParam(MASTER_PARAM, -12.f, 12.f, 0.f, "Master gain", " dB");
        configSwitch(BYPASS_PARAM, 0.f, 1.f, 0.f, "Bypass", {"Off", "On"});
        configInput(IN_L_INPUT, "Audio L / mono");
        configInput(IN_R_INPUT, "Audio R");
        configOutput(OUT_L_OUTPUT, "Audio L");
        configOutput(OUT_R_OUTPUT, "Audio R");
    }

    void updateCoeffs(float sampleRate) {
        for (int i = 0; i < 40; i++) {
            float db = params[BAND_PARAM + i].getValue();
            if (db == lastGain[i] && sampleRate == lastSampleRate)
                continue;
            lastGain[i] = db;
            float f = clamp(bandFreq(i) / sampleRate, 0.0001f, 0.49f);
            float v = std::pow(10.f, db / 20.f);
            // Q ~4.5 suits the ~1/4-octave band spacing with gentle overlap
            for (int ch = 0; ch < 2; ch++)
                filters[ch][i].setParameters(dsp::BiquadFilter::PEAK, f, 4.5f, v);
        }
        lastSampleRate = sampleRate;
    }

    void process(const ProcessArgs& args) override {
        float inL = inputs[IN_L_INPUT].getVoltage();
        float inR = inputs[IN_R_INPUT].isConnected()
            ? inputs[IN_R_INPUT].getVoltage() : inL;

        if (params[BYPASS_PARAM].getValue() > 0.5f) {
            outputs[OUT_L_OUTPUT].setVoltage(inL);
            outputs[OUT_R_OUTPUT].setVoltage(inR);
            return;
        }

        // Refresh coefficients at ~1.5 kHz, only for bands that moved
        if (++coeffDivider >= 32) {
            coeffDivider = 0;
            updateCoeffs(args.sampleRate);
        }

        float x[2] = {inL, inR};
        for (int ch = 0; ch < 2; ch++) {
            for (int i = 0; i < 40; i++) {
                if (std::fabs(lastGain[i]) < 0.01f)
                    continue;  // flat band: skip, saves CPU, stays transparent
                x[ch] = filters[ch][i].process(x[ch]);
            }
        }
        float master = std::pow(10.f, params[MASTER_PARAM].getValue() / 20.f);
        outputs[OUT_L_OUTPUT].setVoltage(clamp(x[0] * master, -12.f, 12.f));
        outputs[OUT_R_OUTPUT].setVoltage(clamp(x[1] * master, -12.f, 12.f));
    }
};

// Narrow vertical slider so all 40 bands fit in one classic graphic-EQ row.
struct NarrowSlider : app::SliderKnob {
    NarrowSlider() {
        box.size = Vec(13.f, 176.f);
    }
    void draw(const DrawArgs& args) override {
        float frac = 0.5f;
        if (getParamQuantity()) {
            float v = getParamQuantity()->getValue();
            float lo = getParamQuantity()->getMinValue();
            float hi = getParamQuantity()->getMaxValue();
            frac = clamp((v - lo) / (hi - lo), 0.f, 1.f);
        }
        float cx = box.size.x / 2.f;
        float top = 6.f, bottom = box.size.y - 6.f;
        float handleY = bottom - frac * (bottom - top);

        // Track
        nvgBeginPath(args.vg);
        nvgRoundedRect(args.vg, cx - 2.f, top, 4.f, bottom - top, 2.f);
        nvgFillColor(args.vg, nvgRGB(0x0a, 0x0a, 0x0c));
        nvgFill(args.vg);
        nvgStrokeColor(args.vg, nvgRGBA(0xff, 0xba, 0x08, 0x55));
        nvgStrokeWidth(args.vg, 0.7f);
        nvgStroke(args.vg);
        // Centre (0 dB) tick
        float midY = (top + bottom) / 2.f;
        nvgBeginPath(args.vg);
        nvgMoveTo(args.vg, cx - 5.f, midY);
        nvgLineTo(args.vg, cx + 5.f, midY);
        nvgStrokeColor(args.vg, nvgRGBA(0xff, 0xf3, 0xe0, 0x99));
        nvgStrokeWidth(args.vg, 1.f);
        nvgStroke(args.vg);
        // Filled portion from centre to handle
        nvgBeginPath(args.vg);
        nvgRoundedRect(args.vg, cx - 2.f, std::min(midY, handleY), 4.f,
                       std::fabs(handleY - midY), 2.f);
        nvgFillColor(args.vg, nvgRGBA(0xff, 0x8c, 0x1a, 0xcc));
        nvgFill(args.vg);
        // Handle
        nvgBeginPath(args.vg);
        nvgRoundedRect(args.vg, 0.5f, handleY - 5.f, box.size.x - 1.f, 10.f, 2.f);
        nvgFillColor(args.vg, nvgRGB(0xff, 0x8c, 0x1a));
        nvgFill(args.vg);
        nvgStrokeColor(args.vg, nvgRGB(0xff, 0xba, 0x08));
        nvgStrokeWidth(args.vg, 1.f);
        nvgStroke(args.vg);
        // Handle grip line
        nvgBeginPath(args.vg);
        nvgMoveTo(args.vg, 2.5f, handleY);
        nvgLineTo(args.vg, box.size.x - 2.5f, handleY);
        nvgStrokeColor(args.vg, nvgRGB(0x1c, 0x1c, 0x20));
        nvgStrokeWidth(args.vg, 1.4f);
        nvgStroke(args.vg);
    }
};

struct EQRunnerWidget : ModuleWidget {
    EQRunnerWidget(EQRunner* module) {
        setModule(module);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/EQRunner.svg")));
        addScrews(this);
        // 40 sliders, x = 30 + i*13.7 (30 .. 564.3), centre y = 168
        for (int i = 0; i < 40; i++) {
            addParam(createParamCentered<NarrowSlider>(
                Vec(30.f + i * 13.7f, 168.f), module, EQRunner::BAND_PARAM + i));
        }
        addInput(createInputCentered<PJ301MPort>(Vec(60, 330), module, EQRunner::IN_L_INPUT));
        addInput(createInputCentered<PJ301MPort>(Vec(115, 330), module, EQRunner::IN_R_INPUT));
        addParam(createParamCentered<CKSS>(Vec(230, 330), module, EQRunner::BYPASS_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(Vec(330, 330), module, EQRunner::MASTER_PARAM));
        addOutput(createOutputCentered<PJ301MPort>(Vec(470, 330), module, EQRunner::OUT_L_OUTPUT));
        addOutput(createOutputCentered<PJ301MPort>(Vec(525, 330), module, EQRunner::OUT_R_OUTPUT));
    }
};

Model* modelEQRunner = createModel<EQRunner, EQRunnerWidget>("EQRunner");

// ToneRunner — sine/tone generator by SquirrelSynths
// BIG frequency knob, fine tune, range switch, animated LED frequency display.
#include "plugin.hpp"
#include <atomic>

struct ToneRunner : Module {
    enum ParamId {
        FREQ_PARAM, FINE_PARAM, RANGE_PARAM, WAVE_PARAM,
        LEVEL_PARAM, FM_AMT_PARAM,
        PARAMS_LEN
    };
    enum InputId { VOCT_INPUT, FM_INPUT, INPUTS_LEN };
    enum OutputId { OUT_OUTPUT, OUTPUTS_LEN };
    enum LightId { LIGHTS_LEN };

    double phase = 0.0;
    std::atomic<float> displayFreq{440.f};

    // Range switch: 0 = LFO, 1 = AUDIO, 2 = HIGH
    static void rangeBounds(int range, float& lo, float& hi) {
        switch (range) {
            case 0:  lo = 0.01f;  hi = 20.f;    break;
            case 2:  lo = 1000.f;  hi = 40000.f; break;
            default: lo = 20.f;    hi = 20000.f; break;
        }
    }

    ToneRunner() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        // Coarse knob is log position 0..1 within the selected range.
        // Default puts AUDIO range near 440 Hz: log(440/20)/log(1000) = 0.447
        configParam(FREQ_PARAM, 0.f, 1.f, 0.447f, "Frequency");
        configParam(FINE_PARAM, -1.f, 1.f, 0.f, "Fine tune", " semitones");
        configSwitch(RANGE_PARAM, 0.f, 2.f, 1.f, "Range",
                     {"LFO 0.01-20 Hz", "Audio 20 Hz-20 kHz", "High 1-40 kHz"});
        configSwitch(WAVE_PARAM, 0.f, 2.f, 0.f, "Waveform",
                     {"Sine", "Triangle", "Square"});
        configParam(LEVEL_PARAM, 0.f, 1.f, 0.5f, "Level", "%", 0.f, 100.f);
        configParam(FM_AMT_PARAM, 0.f, 1.f, 0.f, "FM amount", "%", 0.f, 100.f);
        configInput(VOCT_INPUT, "V/Oct");
        configInput(FM_INPUT, "FM");
        configOutput(OUT_OUTPUT, "Tone out");
    }

    float currentFreq() {
        int range = (int)std::round(params[RANGE_PARAM].getValue());
        float lo, hi;
        rangeBounds(range, lo, hi);
        float f = lo * std::pow(hi / lo, params[FREQ_PARAM].getValue());
        f *= std::pow(2.f, params[FINE_PARAM].getValue() / 12.f);
        if (inputs[VOCT_INPUT].isConnected())
            f *= std::pow(2.f, inputs[VOCT_INPUT].getVoltage());
        if (inputs[FM_INPUT].isConnected())
            f *= std::pow(2.f, inputs[FM_INPUT].getVoltage()
                               * params[FM_AMT_PARAM].getValue());
        return f;
    }

    static float polyBlep(double t, double dt) {
        if (t < dt) {
            t /= dt;
            return (float)(t + t - t * t - 1.0);
        }
        if (t > 1.0 - dt) {
            t = (t - 1.0) / dt;
            return (float)(t * t + t + t + 1.0);
        }
        return 0.f;
    }

    void process(const ProcessArgs& args) override {
        float freq = currentFreq();
        displayFreq.store(freq);
        float nyquist = args.sampleRate * 0.49f;
        float f = clamp(freq, 0.f, nyquist);
        double dt = f / args.sampleRate;
        phase += dt;
        if (phase >= 1.0) phase -= std::floor(phase);

        int wave = (int)std::round(params[WAVE_PARAM].getValue());
        float out;
        if (wave == 1) {
            // Triangle
            out = (float)(phase < 0.5 ? 4.0 * phase - 1.0
                                       : 3.0 - 4.0 * phase);
        } else if (wave == 2) {
            // Square with PolyBLEP anti-aliasing
            out = phase < 0.5 ? 1.f : -1.f;
            out += polyBlep(phase, dt);
            double t2 = phase + 0.5;
            if (t2 >= 1.0) t2 -= 1.0;
            out -= polyBlep(t2, dt);
            out *= 0.8f;
        } else {
            out = (float)std::sin(2.0 * M_PI * phase);
        }
        outputs[OUT_OUTPUT].setVoltage(out * 5.f * params[LEVEL_PARAM].getValue());
    }
};

// Animated retro-LED frequency readout: smoothed rolling value, ghost
// segments behind, orange glow, subtle flicker and scanlines.
struct FreqDisplay : Widget {
    ToneRunner* module = nullptr;
    float shown = 440.f;   // smoothed value, rolls toward the real frequency
    float time = 0.f;

    FreqDisplay() {
        box.size = Vec(214.f, 62.f);
    }

    void step() override {
        Widget::step();
        float target = module ? module->displayFreq.load() : 440.f;
        // Roll in log space so big sweeps sweep and small tweaks settle fast
        float logShown = std::log(std::max(shown, 0.001f));
        float logTarget = std::log(std::max(target, 0.001f));
        logShown += (logTarget - logShown) * 0.18f;
        if (std::fabs(logTarget - logShown) < 0.00005f)
            logShown = logTarget;
        shown = std::exp(logShown);
        time += 1.f / 60.f;
    }

    static std::string formatFreq(float f) {
        if (f < 10.f)    return string::f("%.3f", f);
        if (f < 100.f)   return string::f("%.2f", f);
        if (f < 1000.f)  return string::f("%.1f", f);
        if (f < 10000.f) return string::f("%.0f", f);
        return string::f("%.0f", f);
    }

    void draw(const DrawArgs& args) override {
        // Bezel / glass
        nvgBeginPath(args.vg);
        nvgRoundedRect(args.vg, 0, 0, box.size.x, box.size.y, 8.f);
        nvgFillColor(args.vg, nvgRGB(0x08, 0x05, 0x02));
        nvgFill(args.vg);
        nvgStrokeColor(args.vg, nvgRGB(0xff, 0x8c, 0x1a));
        nvgStrokeWidth(args.vg, 1.6f);
        nvgStroke(args.vg);

        std::shared_ptr<Font> font = APP->window->loadFont(
            asset::system("res/fonts/ShareTechMono-Regular.ttf"));
        if (!font)
            return;
        nvgFontFaceId(args.vg, font->handle);
        nvgTextAlign(args.vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);

        float flicker = 0.92f + 0.08f * std::sin(time * 47.f)
                              * std::sin(time * 13.7f);
        float cx = box.size.x / 2.f - 14.f;
        float cy = box.size.y / 2.f + 2.f;

        // Ghost segments (unlit LED look)
        nvgFontSize(args.vg, 40.f);
        nvgFillColor(args.vg, nvgRGBA(0xff, 0x8c, 0x1a, 26));
        nvgText(args.vg, cx, cy, "88.888", nullptr);

        // Glow passes, then the bright core
        std::string text = formatFreq(shown);
        for (int pass = 0; pass < 3; pass++) {
            float blur = (2 - pass) * 2.2f;
            int alpha = (int)((pass == 2 ? 255 : 70 + pass * 60) * flicker);
            nvgFontBlur(args.vg, blur);
            nvgFillColor(args.vg, pass == 2
                ? nvgRGBA(0xff, 0xd9, 0x8a, alpha)
                : nvgRGBA(0xff, 0x8c, 0x1a, alpha));
            nvgText(args.vg, cx, cy, text.c_str(), nullptr);
        }
        nvgFontBlur(args.vg, 0.f);

        // Unit
        nvgFontSize(args.vg, 17.f);
        nvgFillColor(args.vg, nvgRGBA(0xff, 0xba, 0x08, (int)(230 * flicker)));
        nvgText(args.vg, box.size.x - 24.f, cy + 8.f, "Hz", nullptr);

        // Scanlines
        nvgBeginPath(args.vg);
        for (float y = 4.f; y < box.size.y - 2.f; y += 4.f) {
            nvgMoveTo(args.vg, 4.f, y);
            nvgLineTo(args.vg, box.size.x - 4.f, y);
        }
        nvgStrokeColor(args.vg, nvgRGBA(0x00, 0x00, 0x00, 55));
        nvgStrokeWidth(args.vg, 1.f);
        nvgStroke(args.vg);

        // Glass highlight
        nvgBeginPath(args.vg);
        nvgRoundedRect(args.vg, 3.f, 3.f, box.size.x - 6.f, box.size.y * 0.38f, 6.f);
        nvgFillColor(args.vg, nvgRGBA(0xff, 0xff, 0xff, 14));
        nvgFill(args.vg);
    }
};

struct ToneRunnerWidget : ModuleWidget {
    ToneRunnerWidget(ToneRunner* module) {
        setModule(module);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/ToneRunner.svg")));
        addScrews(this);

        FreqDisplay* display = new FreqDisplay();
        display->module = module;
        display->box.pos = Vec(28.f, 58.f);   // 214 wide, centred on 270 panel
        addChild(display);

        // The BIG frequency knob
        addParam(createParamCentered<RoundHugeBlackKnob>(
            Vec(135, 196), module, ToneRunner::FREQ_PARAM));

        addParam(createParamCentered<RoundBlackKnob>(Vec(45, 272), module, ToneRunner::FINE_PARAM));
        addParam(createParamCentered<CKSSThree>(Vec(105, 272), module, ToneRunner::RANGE_PARAM));
        addParam(createParamCentered<CKSSThree>(Vec(165, 272), module, ToneRunner::WAVE_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(Vec(225, 272), module, ToneRunner::LEVEL_PARAM));

        addInput(createInputCentered<PJ301MPort>(Vec(45, 330), module, ToneRunner::VOCT_INPUT));
        addInput(createInputCentered<PJ301MPort>(Vec(105, 330), module, ToneRunner::FM_INPUT));
        addParam(createParamCentered<RoundSmallBlackKnob>(Vec(165, 330), module, ToneRunner::FM_AMT_PARAM));
        addOutput(createOutputCentered<PJ301MPort>(Vec(225, 330), module, ToneRunner::OUT_OUTPUT));
    }
};

Model* modelToneRunner = createModel<ToneRunner, ToneRunnerWidget>("ToneRunner");

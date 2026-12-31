// QuantRunner — scale quantizer by SquirrelSynths (v2.3.0)
// Continuous quantization, or sample-and-hold when a trigger is patched.
#include "plugin.hpp"

struct QuantRunner : Module {
    enum ParamId { SCALE_PARAM, ROOT_PARAM, PARAMS_LEN };
    enum InputId { CV_INPUT, TRIG_INPUT, INPUTS_LEN };
    enum OutputId { CV_OUTPUT, TRIG_OUTPUT, OUTPUTS_LEN };
    enum LightId { NOTE_LIGHT, LIGHTS_LEN = NOTE_LIGHT + 12 };

    // Semitone masks: Major, Minor, Dorian, Pent major, Pent minor, Blues, Whole, Chromatic
    static const int SCALES[8][12];
    dsp::SchmittTrigger trigTrigger;
    dsp::PulseGenerator trigPulse;
    float held = 0.f;
    int note = 0;

    QuantRunner() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        configSwitch(SCALE_PARAM, 0.f, 7.f, 0.f, "Scale",
                     {"Major", "Minor", "Dorian", "Pentatonic major",
                      "Pentatonic minor", "Blues", "Whole tone", "Chromatic"});
        configSwitch(ROOT_PARAM, 0.f, 11.f, 0.f, "Root",
                     {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"});
        configInput(CV_INPUT, "Pitch CV (V/Oct)");
        configInput(TRIG_INPUT, "Trigger (sample & hold)");
        configOutput(CV_OUTPUT, "Quantized pitch CV");
        configOutput(TRIG_OUTPUT, "Trigger out (note change)");
    }

    float quantize(float v, int scale, int root, int& noteOut) {
        float semis = v * 12.f;
        int base = (int)std::floor(semis);
        float best = 0.f, bestDist = 1e9f;
        int bestNote = 0;
        for (int s = base - 12; s <= base + 12; s++) {
            int pc = ((s - root) % 12 + 12) % 12;
            if (!SCALES[scale][pc]) continue;
            float d = std::fabs(semis - s);
            if (d < bestDist) { bestDist = d; best = (float)s; bestNote = ((s % 12) + 12) % 12; }
        }
        noteOut = bestNote;
        return best / 12.f;
    }

    void process(const ProcessArgs& args) override {
        int scale = clamp((int)std::round(params[SCALE_PARAM].getValue()), 0, 7);
        int root = clamp((int)std::round(params[ROOT_PARAM].getValue()), 0, 11);
        bool trigPatched = inputs[TRIG_INPUT].isConnected();
        bool fire = trigTrigger.process(inputs[TRIG_INPUT].getVoltage(), 0.1f, 2.f);
        if (!trigPatched || fire) {
            int n = note;
            float q = quantize(inputs[CV_INPUT].getVoltage(), scale, root, n);
            if (q != held) trigPulse.trigger(0.01f);
            held = q;
            note = n;
        }
        outputs[CV_OUTPUT].setVoltage(held);
        outputs[TRIG_OUTPUT].setVoltage(trigPulse.process(args.sampleTime) ? 10.f : 0.f);
        for (int i = 0; i < 12; i++)
            lights[NOTE_LIGHT + i].setBrightness(i == note ? 1.f : 0.f);
    }
};
const int QuantRunner::SCALES[8][12] = {
    {1,0,1,0,1,1,0,1,0,1,0,1},  // Major
    {1,0,1,1,0,1,0,1,1,0,1,0},  // Minor
    {1,0,1,1,0,1,0,1,0,1,1,0},  // Dorian
    {1,0,1,0,1,0,0,1,0,1,0,0},  // Pent major
    {1,0,0,1,0,1,0,1,0,0,1,0},  // Pent minor
    {1,0,0,1,0,1,1,1,0,0,1,0},  // Blues
    {1,0,1,0,1,0,1,0,1,0,1,0},  // Whole tone
    {1,1,1,1,1,1,1,1,1,1,1,1},  // Chromatic
};

struct QuantRunnerWidget : ModuleWidget {
    QuantRunnerWidget(QuantRunner* module) {
        setModule(module);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/QuantRunner.svg")));
        addScrews(this);
        addInput(createInputCentered<PJ301MPort>(Vec(45, 125), module, QuantRunner::CV_INPUT));
        addInput(createInputCentered<PJ301MPort>(Vec(125, 125), module, QuantRunner::TRIG_INPUT));
        addParam(createParamCentered<RoundBlackKnob>(Vec(45, 205), module, QuantRunner::SCALE_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(Vec(125, 205), module, QuantRunner::ROOT_PARAM));
        for (int i = 0; i < 12; i++)
            addChild(createLightCentered<SmallLight<YellowLight>>(
                Vec(24.f + i * 12.f, 262.f), module, QuantRunner::NOTE_LIGHT + i));
        addOutput(createOutputCentered<PJ301MPort>(Vec(45, 330), module, QuantRunner::CV_OUTPUT));
        addOutput(createOutputCentered<PJ301MPort>(Vec(125, 330), module, QuantRunner::TRIG_OUTPUT));
    }
};

Model* modelQuantRunner = createModel<QuantRunner, QuantRunnerWidget>("QuantRunner");

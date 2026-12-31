// SampleRunner — 4-channel sample player by SquirrelSynths (Dec 31, 2026)
// Right-click module -> "Load sample Ch N..." (WAV, PCM 16/24/32 or float,
// mono/stereo downmixed). Paths saved in patch JSON and reloaded on open.
// Per channel: TRIG in, PITCH knob (+/-12 semitones), LEVEL knob, OUT.
// MIX OUT sums all channels through MASTER LEVEL.
// NOTE: file loading is desktop-only; on MetaModule there is no file
// dialog/filesystem access for this, so samples would need to be baked in
// or loaded by other means there. DSP itself is light/standard.
#include "plugin.hpp"
#include <osdialog.h>
#include <vector>
#include <fstream>
#include <cstring>

static bool loadWav(const std::string& path, std::vector<float>& out, float& sr) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    auto read32 = [&]() { uint32_t v = 0; f.read((char*)&v, 4); return v; };
    auto read16 = [&]() { uint16_t v = 0; f.read((char*)&v, 2); return v; };
    char tag[4];
    f.read(tag, 4); if (std::strncmp(tag, "RIFF", 4)) return false;
    read32();
    f.read(tag, 4); if (std::strncmp(tag, "WAVE", 4)) return false;
    uint16_t fmt = 0, channels = 0, bits = 0;
    uint32_t rate = 0;
    std::vector<char> data;
    while (f) {
        f.read(tag, 4); if (!f) break;
        uint32_t size = read32();
        if (!std::strncmp(tag, "fmt ", 4)) {
            fmt = read16(); channels = read16(); rate = read32();
            read32(); read16(); bits = read16();
            if (size > 16) f.seekg(size - 16, std::ios::cur);
        } else if (!std::strncmp(tag, "data", 4)) {
            data.resize(size);
            f.read(data.data(), size);
            break;
        } else {
            f.seekg(size + (size & 1), std::ios::cur);
        }
    }
    if (data.empty() || channels == 0 || rate == 0) return false;
    int bytes = bits / 8;
    if (bytes == 0) return false;
    size_t frames = data.size() / (bytes * channels);
    out.clear(); out.reserve(frames);
    for (size_t i = 0; i < frames; i++) {
        float sum = 0.f;
        for (int c = 0; c < channels; c++) {
            const unsigned char* p =
                (const unsigned char*)data.data() + (i * channels + c) * bytes;
            float v = 0.f;
            if (fmt == 3 && bits == 32) { std::memcpy(&v, p, 4); }
            else if (bits == 16) { int16_t s; std::memcpy(&s, p, 2); v = s / 32768.f; }
            else if (bits == 24) {
                int32_t s = p[0] | (p[1] << 8) | (p[2] << 16);
                if (s & 0x800000) s |= ~0xffffff;
                v = s / 8388608.f;
            } else if (bits == 32) { int32_t s; std::memcpy(&s, p, 4); v = s / 2147483648.f; }
            else if (bits == 8) { v = (p[0] - 128) / 128.f; }
            sum += v;
        }
        out.push_back(sum / channels * 5.f);  // scale to modular-ish volts
    }
    sr = (float)rate;
    return true;
}

struct SampleRunner : Module {
    enum ParamId { PITCH_PARAM, LEVEL_PARAM = PITCH_PARAM + 4,
                   MASTER_PARAM = LEVEL_PARAM + 4, PARAMS_LEN };
    enum InputId { TRIG_INPUT, INPUTS_LEN = TRIG_INPUT + 4 };
    enum OutputId { AUDIO_OUTPUT, MIX_OUTPUT = AUDIO_OUTPUT + 4, OUTPUTS_LEN };
    enum LightId { PLAY_LIGHT, LIGHTS_LEN = PLAY_LIGHT + 4 };

    struct Channel {
        std::vector<float> sample;
        float sr = 48000.f;
        double pos = 0.0;
        bool playing = false;
        std::string path;
    };
    Channel ch[4];
    dsp::SchmittTrigger trig[4];

    SampleRunner() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        for (int i = 0; i < 4; i++) {
            configParam(PITCH_PARAM + i, -12.f, 12.f, 0.f,
                        string::f("Ch%d pitch", i + 1), " st");
            configParam(LEVEL_PARAM + i, 0.f, 1.5f, 1.f,
                        string::f("Ch%d level", i + 1), "%", 0.f, 100.f);
            configInput(TRIG_INPUT + i, string::f("Ch%d trigger", i + 1));
            configOutput(AUDIO_OUTPUT + i, string::f("Ch%d audio", i + 1));
        }
        configParam(MASTER_PARAM, 0.f, 1.5f, 1.f, "Master level", "%", 0.f, 100.f);
        configOutput(MIX_OUTPUT, "Mix");
    }

    bool loadSample(int i, const std::string& path) {
        std::vector<float> s; float sr = 48000.f;
        if (!loadWav(path, s, sr)) return false;
        ch[i].sample = std::move(s);
        ch[i].sr = sr; ch[i].path = path; ch[i].playing = false; ch[i].pos = 0;
        return true;
    }

    json_t* dataToJson() override {
        json_t* root = json_object();
        for (int i = 0; i < 4; i++)
            json_object_set_new(root, string::f("sample%d", i).c_str(),
                                json_string(ch[i].path.c_str()));
        return root;
    }
    void dataFromJson(json_t* root) override {
        for (int i = 0; i < 4; i++) {
            json_t* j = json_object_get(root, string::f("sample%d", i).c_str());
            if (j && json_is_string(j)) {
                std::string p = json_string_value(j);
                if (!p.empty()) loadSample(i, p);
            }
        }
    }

    void process(const ProcessArgs& args) override {
        float mix = 0.f;
        for (int i = 0; i < 4; i++) {
            Channel& c = ch[i];
            if (trig[i].process(inputs[TRIG_INPUT + i].getVoltage(), 0.1f, 2.f) &&
                !c.sample.empty()) {
                c.playing = true; c.pos = 0.0;
            }
            float out = 0.f;
            if (c.playing && !c.sample.empty()) {
                size_t idx = (size_t)c.pos;
                if (idx >= c.sample.size()) { c.playing = false; }
                else {
                    float frac = (float)(c.pos - idx);
                    float a = c.sample[idx];
                    float b = idx + 1 < c.sample.size() ? c.sample[idx + 1] : a;
                    out = (a * (1.f - frac) + b * frac) *
                          params[LEVEL_PARAM + i].getValue();
                    double ratio = std::pow(2.0, params[PITCH_PARAM + i].getValue() / 12.0);
                    c.pos += ratio * c.sr / args.sampleRate;
                }
            }
            outputs[AUDIO_OUTPUT + i].setVoltage(clamp(out, -12.f, 12.f));
            mix += out;
            lights[PLAY_LIGHT + i].setBrightness(c.playing ? 1.f : 0.f);
        }
        outputs[MIX_OUTPUT].setVoltage(
            clamp(mix * params[MASTER_PARAM].getValue(), -12.f, 12.f));
    }
};

struct SampleRunnerWidget : ModuleWidget {
    SampleRunnerWidget(SampleRunner* module) {
        setModule(module);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/SampleRunner.svg")));
        addScrews(this);
        for (int i = 0; i < 4; i++) {
            float y = 118.f + i * 50.f;
            addInput(createInputCentered<PJ301MPort>(Vec(62, y), module, SampleRunner::TRIG_INPUT + i));
            addChild(createLightCentered<SmallLight<GreenLight>>(Vec(62, y - 20), module, SampleRunner::PLAY_LIGHT + i));
            addParam(createParamCentered<RoundSmallBlackKnob>(Vec(118, y), module, SampleRunner::PITCH_PARAM + i));
            addParam(createParamCentered<RoundSmallBlackKnob>(Vec(168, y), module, SampleRunner::LEVEL_PARAM + i));
            addOutput(createOutputCentered<PJ301MPort>(Vec(222, y), module, SampleRunner::AUDIO_OUTPUT + i));
        }
        addOutput(createOutputCentered<PJ301MPort>(Vec(90, 332), module, SampleRunner::MIX_OUTPUT));
        addParam(createParamCentered<RoundBlackKnob>(Vec(180, 332), module, SampleRunner::MASTER_PARAM));
    }
    void appendContextMenu(ui::Menu* menu) override {
        SampleRunner* m = dynamic_cast<SampleRunner*>(module);
        if (!m) return;
        menu->addChild(new ui::MenuSeparator);
        for (int i = 0; i < 4; i++) {
            std::string label = string::f("Load sample Ch%d (WAV)...", i + 1);
            if (!m->ch[i].path.empty())
                label += "  [" + system::getFilename(m->ch[i].path) + "]";
            menu->addChild(createMenuItem(label, "", [m, i]() {
                osdialog_filters* filters = osdialog_filters_parse("WAV:wav");
                char* path = osdialog_file(OSDIALOG_OPEN, NULL, NULL, filters);
                osdialog_filters_free(filters);
                if (path) { m->loadSample(i, path); std::free(path); }
            }));
        }
    }
};

Model* modelSampleRunner = createModel<SampleRunner, SampleRunnerWidget>("SampleRunner");

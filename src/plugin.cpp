#include "plugin.hpp"
Plugin* pluginInstance;
void init(Plugin* p) {
    pluginInstance = p;
    p->addModel(modelGateRunner);
    p->addModel(modelLoopRunner);
    p->addModel(modelStutterRunner);
    p->addModel(modelSampleRunner);
    p->addModel(modelEQRunner);
    p->addModel(modelToneRunner);
    p->addModel(modelClockRunner);
    p->addModel(modelChanceRunner);
    p->addModel(modelQuantRunner);
    p->addModel(modelTalkRunner);
    p->addModel(modelMixRunner);
    p->addModel(modelSpectralRunner);
    p->addModel(modelChaosRunner);
    p->addModel(modelAcornRunner);
    p->addModel(modelFenceRunner);
    p->addModel(modelPurrRunner);
    p->addModel(modelBurrowRunner);
}

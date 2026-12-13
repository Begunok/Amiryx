#include "src/core/scene_tools.h"
#include "src/core/mesh_modeling.h"
#include <chrono>
#include <iostream>
int main() {
  StudioMesh m;
  std::set<uint32_t> mask;
  for(uint32_t i=0;i<8000;++i) {
    m.Positions.insert(m.Positions.end(),{float(i%100),float(i/100),0});
    mask.insert(i);
  }
  std::vector<uint32_t> path;
  for(uint32_t i=0;i<250;++i) path.push_back((i*37)%8000);
  std::vector<double> times;
  for(int n=0;n<11;++n) {
    auto before=std::chrono::steady_clock::now();
    Model::StrokeVertexColors(m,mask,path,{0,.5f,1},2.f,.5f);
    times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-before).count());
  }
  std::sort(times.begin(),times.end());
  std::cout<<"8000 mask x 250 samples, 11 runs, milliseconds median: "<<times[5]<<", max: "<<times[10]<<", sample: "<<m.Colors[0]<<"\n";
}

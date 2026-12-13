#include "src/core/scene_tools.h"
#include "src/core/mesh_modeling.h"
#include <cassert>
#include <iostream>
static double Volume(const GameObject& o){auto m=Model::FromObject(o);double v=0;for(size_t i=0;i<m.Indices.size();i+=3)v+=Dot(Model::Point(m,m.Indices[i]),Cross(Model::Point(m,m.Indices[i+1]),Model::Point(m,m.Indices[i+2])))/6;return std::abs(v);}
static void TestInset() {
    StudioMesh original;
    original.Positions = {0,0,0, 1,0,0, 2,0,0, 0,1,0, 1,1,0, 2,1,0};
    original.Faces = {{0,1,4,3},{1,2,5,4}};
    original.FaceMaterials = {1,2};
    original.Seams = {Model::Edge(1,4)};
    for (size_t i = 0; i < original.Positions.size(); i += 3) {
        const float u = original.Positions[i] * .5f, v = original.Positions[i+1];
        original.UV.insert(original.UV.end(),{u,v});
        original.Colors.insert(original.Colors.end(),{u,v,1});
    }
    Model::Triangulate(original);
    auto inset = original;
    Model::InsetIndividual(inset,{0,1},.2);
    assert(inset.Faces.size()==10 && inset.Positions.size()/3==14);
    assert((inset.Faces[0]==std::vector<uint32_t>{6,7,8,9}));
    assert((inset.Faces[1]==std::vector<uint32_t>{10,11,12,13}));
    assert((inset.Faces[2]==std::vector<uint32_t>{0,1,7,6}));
    assert((inset.FaceMaterials==std::vector<uint32_t>{1,2,1,1,1,1,2,2,2,2}));
    assert(inset.Seams==original.Seams);
    assert(std::equal(original.Positions.begin(),original.Positions.end(),inset.Positions.begin()));
    assert(std::abs(inset.Positions[6*3]-.2f)<1e-6f);
    assert(std::abs(inset.Positions[6*3+1]-.2f)<1e-6f);
    assert(std::abs(inset.Positions[10*3]-1.2f)<1e-6f);
    assert(std::abs(inset.UV[6*2]-.1f)<1e-6f && std::abs(inset.UV[6*2+1]-.2f)<1e-6f);
    assert(std::abs(inset.Colors[6*3]-.1f)<1e-6f && std::abs(inset.Colors[6*3+1]-.2f)<1e-6f && inset.Colors[6*3+2]==1.f);
    double area = 0;
    for (size_t i = 0; i < inset.Indices.size(); i += 3) {
        const auto a=Model::Point(inset,inset.Indices[i]), b=Model::Point(inset,inset.Indices[i+1]), c=Model::Point(inset,inset.Indices[i+2]);
        const auto normal=Cross(Subtract(b,a),Subtract(c,a));
        assert(normal.z>0);
        area += double(normal.z)/2;
    }
    assert(std::abs(area-2.)<1e-6);
    GameObject roundtrip("Inset");
    Model::SetEditable(roundtrip,inset);
    auto restored=Model::Editable(roundtrip);
    assert(restored.Faces==inset.Faces && restored.Seams==inset.Seams &&
           restored.Positions==inset.Positions && restored.UV==inset.UV &&
           restored.Colors==inset.Colors && restored.FaceMaterials==inset.FaceMaterials);
    for (int kind=0;kind<6;++kind) {
        auto bad=original;
        if (kind==2) bad.Positions[4*3+2]=.1f; // Nonplanar.
        if (kind==3) { bad.Positions[4*3]=.25f; bad.Positions[4*3+1]=.25f; } // Concave.
        if (kind==5) bad.Faces[1]=std::vector<uint32_t>(257,0); // Work cap.
        const auto before=bad;
        bool rejected=false;
        try { Model::InsetIndividual(bad,{0,kind==4?2u:1u},kind==0?.5:kind==1?.8:.2); }
        catch (const std::runtime_error&) { rejected=true; }
        assert(rejected && before.Positions==bad.Positions && before.Faces==bad.Faces &&
               before.Indices==bad.Indices && before.UV==bad.UV && before.Colors==bad.Colors &&
               before.FaceMaterials==bad.FaceMaterials && before.Seams==bad.Seams);
    }
}
static void TestInsetRegion() {
    StudioMesh original;
    original.Positions={0,0,0, 1,0,0, 2,0,0, 0,1,0, 1,1,0, 2,1,0};
    original.Faces={{0,1,4,3},{1,2,5,4}};
    original.FaceMaterials={1,2};
    original.Seams={Model::Edge(0,1),Model::Edge(1,4)};
    for(size_t i=0;i<original.Positions.size();i+=3){
        const float u=original.Positions[i]*.5f,v=original.Positions[i+1];
        original.UV.insert(original.UV.end(),{u,v});
        original.Colors.insert(original.Colors.end(),{u,v,1});
    }
    Model::Triangulate(original);
    auto region=original;
    Model::InsetRegion(region,{0,1},.2);
    assert(region.Positions.size()/3==12 && region.Faces.size()==8);
    assert(region.Faces[0][1]==region.Faces[1][0]);
    assert(region.Faces[0][2]==region.Faces[1][3]);
    assert((region.FaceMaterials==std::vector<uint32_t>{1,2,1,2,2,2,1,1}));
    assert(std::count(region.Seams.begin(),region.Seams.end(),Model::Edge(0,1))==1);
    assert(std::count(region.Seams.begin(),region.Seams.end(),Model::Edge(1,4))==0);
    assert(std::count(region.Seams.begin(),region.Seams.end(),Model::Edge(region.Faces[0][1],region.Faces[0][2]))==1);
    assert(std::equal(original.Positions.begin(),original.Positions.end(),region.Positions.begin()));
    for(size_t i=6;i<12;++i){
        const auto v=Model::Point(region,uint32_t(i));
        assert(std::abs(region.UV[i*2]-.5f*v.x)<1e-6f && std::abs(region.UV[i*2+1]-v.y)<1e-6f);
        assert(std::abs(region.Colors[i*3]-.5f*v.x)<1e-6f && std::abs(region.Colors[i*3+1]-v.y)<1e-6f);
    }
    double area=0;
    for(size_t i=0;i<region.Indices.size();i+=3){
        auto a=Model::Point(region,region.Indices[i]), b=Model::Point(region,region.Indices[i+1]), c=Model::Point(region,region.Indices[i+2]);
        const float z=Cross(Subtract(b,a),Subtract(c,a)).z;
        assert(z>0);area+=z*.5;
    }
    assert(std::abs(area-2.)<1e-6);
    StudioMesh nonlinear;
    nonlinear.Positions={0,0,0, 1,0,0, 1,1,0, 0,1,0};
    nonlinear.Faces={{0,1,2,3}};
    nonlinear.UV={0,0, 1,0, 0,1, 0,1};
    Model::Triangulate(nonlinear);
    Model::InsetRegion(nonlinear,{0},.2);
    assert(std::abs(nonlinear.UV[8]-.2f)<1e-6f); // Original ear, not a diagonal fan.
    auto reversed=original;
    for(auto &face:reversed.Faces) std::reverse(face.begin(),face.end());
    Model::InsetRegion(reversed,{0,1},.2);
    assert(reversed.Faces.size()==8);
    auto rejects=[](StudioMesh input,const std::set<uint32_t>& selection,double width) {
        const auto before=input;
        bool rejected=false;
        try {Model::InsetRegion(input,selection,width);}
        catch(const std::runtime_error&){rejected=true;}
        assert(rejected && input.Positions==before.Positions && input.Indices==before.Indices &&
               input.Faces==before.Faces && input.UV==before.UV && input.Colors==before.Colors &&
               input.FaceMaterials==before.FaceMaterials && input.Seams==before.Seams);
    };
    rejects(original,{0,1},.5);
    auto tilted=original;tilted.Positions[5*3+2]=.2f;
    rejects(tilted,{0,1},.2);
    auto disconnected=original;disconnected.Faces[1]={1,2,5};
    rejects(disconnected,{0,1},.2);
    auto concave=original;concave.Positions[4*3+1]=.5f;
    rejects(concave,{0,1},.2);
    StudioMesh grid;
    for(uint32_t y=0;y<4;++y)
        for(uint32_t x=0;x<4;++x)grid.Positions.insert(grid.Positions.end(),{float(x),float(y),0.f});
    for(uint32_t y=0;y<3;++y)
        for(uint32_t x=0;x<3;++x){const uint32_t i=y*4+x;grid.Faces.push_back({i,i+1,i+5,i+4});}
    rejects(grid,{0,1,2,3,5,6,7,8},.2);
    auto center=grid;
    Model::InsetRegion(center,{0,1,2,3,4,5,6,7,8},.2);
    assert(center.Faces.size()==21 && center.Faces[4]==grid.Faces[4]); // Interior vertices stay put.
    std::cout << "PASS: connected inset, shared edge, material borders, UVs and invalid boundaries\n";
}
static void TestSnap() {
    StudioMesh original;
    original.Positions={0,0,0, 1,0,0, 0,1,0, 2,0,2, 4,0,2, 2,1,2};
    original.Faces={{0,1,2},{3,4,5}};
    original.FaceMaterials={1,2};
    original.Seams={Model::Edge(0,1)};
    original.Colors.assign(18,.75f);
    original.UV.assign(12,.25f);
    auto mesh=original;
    Model::SnapElements(mesh,{0,1},4,3);
    assert(mesh.Positions[0]==2.5f && mesh.Positions[3]==3.5f);
    assert(mesh.Positions[2]==2 && mesh.Positions[5]==2);
    assert(std::equal(mesh.Positions.begin()+6,mesh.Positions.end(),original.Positions.begin()+6));
    assert(mesh.Faces==original.Faces && mesh.Seams==original.Seams &&
           mesh.Colors==original.Colors && mesh.FaceMaterials==original.FaceMaterials &&
           mesh.UV==original.UV);
    auto exact=original;
    exact.Positions[0]=1e8f;
    exact.Positions[9]=.0001f;
    Model::SnapElements(exact,{0},3,3);
    assert(exact.Positions[0]==exact.Positions[9]);
    for (int kind=0;kind<6;++kind) {
        auto bad=original;
        if(kind==5) {bad.Positions[9]=1e8f;bad.Positions[3]=100.f;}
        const auto before=bad;
        bool rejected=false;
        try {
            std::set<uint32_t> selection={0};
            if(kind==0) selection.clear();
            if(kind==5) selection.insert(1);
            const uint32_t a=kind==1?0:kind==2?6:kind==3?1:3;
            Model::SnapElements(bad,selection,a,kind==4?2:a);
        } catch(const std::runtime_error&) { rejected=true; }
        assert(rejected && before.Positions==bad.Positions && before.Faces==bad.Faces &&
               before.Normals==bad.Normals && before.Indices==bad.Indices);
    }
    std::cout << "PASS: vertex and edge midpoint snapping, attributes and atomic rejection\n";
}
static void TestProportionalMove() {
    using Model::MoveFalloff;
    StudioMesh original;
    original.Positions={0,0,0, .25f,0,0, 1,0,0, 2,0,0, 0,0,0};
    for (auto mode : {MoveFalloff::Off, MoveFalloff::Linear, MoveFalloff::Smooth}) {
        auto mesh=original;
        Model::MoveElements(mesh,{0,3},{0,1,0},mode,1.f);
        assert(mesh.Positions[1]==1 && mesh.Positions[10]==1);
        assert(mesh.Positions[4]==(mode==MoveFalloff::Off?0.f:mode==MoveFalloff::Linear?.75f:.84375f));
        assert(mesh.Positions[7]==0 && mesh.Positions[13]==(mode==MoveFalloff::Off?0:1));
    }
    auto overlap=original;
    Model::MoveElements(overlap,{0,3},{0,2,0},MoveFalloff::Linear,2.f);
    assert(overlap.Positions[7]==1 && overlap.Positions[4]==1.75f);
    const auto inf=std::numeric_limits<float>::infinity();
    for (int kind=0;kind<7;++kind) {
        auto mesh=original;
        std::set<uint32_t> selection={0,3};
        if(kind==0) selection.insert(5);
        if(kind==1) mesh.Positions[10]=1e8f;
        if(kind==2) {
            mesh.Positions.resize(6000*3);
            for(uint32_t i=0;i<3000;++i) selection.insert(i);
        }
        const auto before=mesh.Positions;
        bool rejected=false;
        try {
            Model::MoveElements(mesh,selection,{0,kind==3?inf:100.f,0},MoveFalloff::Linear,
                                kind==4?0.f:kind==5?10001.f:kind==6?inf:1.f);
        } catch(const std::runtime_error&) { rejected=true; }
        assert(rejected && before==mesh.Positions);
    }
    std::cout << "PASS: proportional move weights, exact default, atomic limits\n";
}
static void TestVertexStamp() {
    StudioMesh original;
    original.Positions={0,0,0, .5f,0,0, 1,0,0, 0,.25f,0, 2,0,0};
    original.Faces={{0,1,3},{1,2,3}};
    original.Seams={Model::Edge(0,1)};
    original.UV.assign(10,.25f);
    Model::Triangulate(original);
    auto m=original;
    Model::StampVertexColors(m,{0,1,2,4},0,{0,.5f,1},1.f,.5f);
    assert(m.Colors[0]==.5f && m.Colors[1]==.75f && m.Colors[2]==1.f);
    assert(m.Colors[3]==.75f && m.Colors[4]==.875f && m.Colors[5]==1.f);
    for(size_t i=6;i<m.Colors.size();++i) assert(m.Colors[i]==1.f);
    Model::StampVertexColors(m,{0,1},0,{0,0,0},1.f,.5f);
    assert(m.Colors[0]==.25f && m.Colors[3]==.5625f);
    assert(m.Positions==original.Positions && m.Indices==original.Indices &&
           m.Faces==original.Faces && m.Seams==original.Seams &&
           m.Normals==original.Normals && m.UV==original.UV);
    const auto nan=std::numeric_limits<float>::quiet_NaN();
    for (int kind=0;kind<11;++kind) {
        auto bad=original;
        bool rejected=false;
        try {
            std::set<uint32_t> mask={0,1};
            if(kind==0) mask.clear();
            if(kind==1) mask.insert(5);
            Model::StampVertexColors(bad,mask,kind==2?3:0,
                {0,kind==3?nan:kind==4?1.1f:1.f,0},
                kind==5?nan:kind==6?0.f:kind==7?10001.f:1.f,
                kind==8?0.f:kind==9?1.1f:kind==10?nan:.5f);
        } catch(const std::runtime_error&) { rejected=true; }
        assert(rejected && bad.Colors.empty() && bad.Positions==original.Positions);
    }
    std::cout << "PASS: masked linear vertex stamp, repeat blend, bounds and atomic rejection\n";
}
static void TestCutBorders() {
    // Loop crosses (1,4); Knife joins (0,4). Neither crosses (3,4).
    StudioMesh m;
    m.Positions={0,0,0, 1,0,0, 2,0,0, 0,1,0, 1,1,0, 2,1,0, .5f,2,0, .5f,1,1};
    m.Faces={{0,1,4,3},{1,2,5,4},{3,4,6}};
    Model::Triangulate(m);
    for (bool knife:{false,true}) {
        auto preview=[&](const StudioMesh &mesh) {
            return knife ? Model::PreviewKnife(mesh,Model::Edge(0,4))
                         : Model::PreviewLoopCut(mesh,Model::Edge(1,4));
        };
        const auto cut=preview(m);
        assert(cut.Mesh.Faces[2]==m.Faces[2] && cut.Mesh.Indices.size()==(knife?15u:27u));
        for (bool third:{false,true}) {
            auto bad=m;
            if (third) bad.Faces.push_back({4,3,7});
            else bad.Faces[2]={4,3,6};
            Model::Triangulate(bad);
            const auto before=bad;
            bool rejected=false;
            try {preview(bad);}
            catch (const std::runtime_error &) {rejected=true;}
            assert(rejected && before.Faces==bad.Faces && before.Positions==bad.Positions &&
                   before.Indices==bad.Indices && before.Normals==bad.Normals);
        }
    }
    std::cout << "PASS: loop and knife accept adjacent triangle, reject reversed or three-face borders\n";
}
static void TestLoopCut() {
    StudioMesh original;
    original.Positions={0,0,0, 1,0,0, 2,0,0, 0,1,0, 1,1,0, 2,1,0};
    original.Faces={{0,1,4,3},{1,2,5,4}};
    original.Seams={Model::Edge(1,4),Model::Edge(0,1)};
    original.FaceMaterials={1,2};
    for(size_t i=0;i<6;++i) {
        const float u=original.Positions[3*i]*.5f,v=original.Positions[3*i+1];
        original.UV.insert(original.UV.end(),{u,v});
        original.Colors.insert(original.Colors.end(),{u,v,1});
    }
    Model::Triangulate(original);
    const auto plan=Model::PreviewLoopCut(original,Model::Edge(1,4));
    const auto &m=plan.Mesh;
    assert(plan.Lines.size()==2 && m.Faces.size()==4 && m.Positions.size()==27);
    assert(original.Faces.size()==2 && original.Positions.size()==18 && original.Seams.size()==2);
    assert((m.FaceMaterials==std::vector<uint32_t>{1,2,1,2}));
    assert((m.Seams==std::vector<uint64_t>{Model::Edge(1,6),Model::Edge(6,4),Model::Edge(0,1)}));
    for(uint32_t i=6;i<9;++i) {
        assert(m.Positions[3*i+1]==.5f && m.UV[2*i+1]==.5f && m.Colors[3*i+1]==.5f);
        assert(m.UV[2*i]==m.Positions[3*i]*.5f && m.Colors[3*i]==m.UV[2*i]);
    }
    std::map<uint64_t,int> count;
    for(const auto &f:m.Faces) {
        assert(f.size()==4 && std::count(f.begin(),f.end(),6)==1);
        for(size_t j=0;j<4;++j) ++count[Model::Edge(f[j],f[(j+1)%4])];
    }
    assert(!count.count(Model::Edge(1,4)) && count[Model::Edge(1,6)]==2 && count[Model::Edge(4,6)]==2);
    assert(Model::PreviewLoopCut(original,Model::Edge(0,3)).Lines.size()==2);
    GameObject cube("Loop cube");
    auto closed=Model::FromObject(cube);
    Model::Polygonize(closed);
    const auto loop=Model::PreviewLoopCut(closed,Model::Edge(closed.Faces[0][0],closed.Faces[0][1]));
    assert(loop.Lines.size()==4 && loop.Mesh.Faces.size()==10 && loop.Mesh.Positions.size()==36);
    for(int kind=0;kind<6;++kind) {
        auto bad=original;
        if(kind==0) bad.Faces[1]={1,2,4};
        if(kind==1) std::reverse(bad.Faces[1].begin(),bad.Faces[1].end());
        if(kind==2) { bad.Faces.push_back({1,4,3}); bad.FaceMaterials.push_back(1); }
        if(kind==3) bad.Positions[17]=.2f;
        if(kind==4) bad.Positions[15]=.5f;
        const auto before=bad;
        bool rejected=false;
        try { Model::PreviewLoopCut(bad,kind==5?Model::Edge(0,5):Model::Edge(1,4)); }
        catch(const std::runtime_error&) { rejected=true; }
        assert(rejected && before.Positions==bad.Positions && before.Faces==bad.Faces &&
               before.Indices==bad.Indices && before.UV==bad.UV && before.Colors==bad.Colors &&
               before.Seams==bad.Seams && before.FaceMaterials==bad.FaceMaterials);
    }
    auto duplicate=original;
    duplicate.Faces[1]={3,4,1,0};
    bool rejected=false;
    try { Model::PreviewLoopCut(duplicate,Model::Edge(1,4)); }
    catch (const std::runtime_error&) { rejected=true; }
    assert(rejected);
    StudioMesh strip;
    for(uint32_t x=0;x<=1025;++x) {
        strip.Positions.insert(strip.Positions.end(),{float(x),0,0,float(x),1,0});
        if(x) strip.Faces.push_back({2*x-2,2*x,2*x+1,2*x-1});
    }
    rejected=false;
    try { Model::PreviewLoopCut(strip,Model::Edge(0,1)); }
    catch (const std::runtime_error&) { rejected=true; }
    assert(rejected && strip.Faces.size()==1025 && strip.Positions.size()==1026*6);
    std::cout << "PASS: open and closed loop cuts, shared mids, seams, UV, colors and rejection\n";
}
static void TestSelectedBevel() {
    StudioMesh box;
    box.Positions={0,0,0, 1,0,0, 1,1,0, 0,1,0, 0,0,1, 1,0,1, 1,1,1, 0,1,1};
    box.Faces={{3,2,1,0},{4,5,6,7},{0,1,5,4},{1,2,6,5},{2,3,7,6},{3,0,4,7}};
    box.FaceMaterials={0,0,1,0,1,0};
    box.Seams={Model::Edge(0,1),Model::Edge(0,3),Model::Edge(1,5)};
    box.Colors=box.Positions;
    for (size_t i=0;i<8;++i) box.UV.insert(box.UV.end(),{box.Positions[3*i+1],box.Positions[3*i+2]});
    const auto seed=Model::Edge(0,1);
    auto result=Model::PreviewEdgeBevel(box,seed,.25f);
    const auto &m=result.Mesh;
    assert(result.Lines.size()==4 && m.Faces.size()==7 && m.Positions.size()==30);
    assert(m.Colors==m.Positions && m.UV[1]==.25f && m.UV[18]==.25f);
    assert(m.FaceMaterials.back()==1 && m.Seams.size()==4);
    assert((m.Seams==std::vector<uint64_t>{seed,Model::Edge(8,9),Model::Edge(9,3),Model::Edge(1,5)}));
    for (int winding=0;winding<2;++winding) {
        for (auto &f:box.Faces) std::reverse(f.begin(),f.end());
        for (const auto &f:box.Faces) for (size_t j=0;j<f.size();++j) {
            const auto edge=Model::Edge(f[j],f[(j+1)%f.size()]);
            const auto cut=Model::PreviewEdgeBevel(box,edge,.25f).Mesh;
            std::map<uint64_t,int> count;
            for (const auto &side:cut.Faces) for (size_t i=0;i<side.size();++i)
                ++count[Model::Edge(side[i],side[(i+1)%side.size()])];
            assert(count.size()==15);
            for (auto entry:count) assert(entry.second==2);
            GameObject object("Single edge");
            Model::ToObject(object,cut);
            assert(std::abs(Volume(object)-.96875)<1e-6);
            assert(cut.Colors==cut.Positions);
        }
    }
    for (int i=0;i<10;++i) {
        auto bad=box;
        auto edge=seed;
        float width=.25f;
        if (i==0) bad.Faces.pop_back();
        if (i==1) std::reverse(bad.Faces[0].begin(),bad.Faces[0].end());
        if (i==2) width=.46f;
        if (i==3) width=std::numeric_limits<float>::quiet_NaN();
        if (i==4) edge=Model::Edge(0,2);
        if (i==5) bad.Positions[3]=0;
        if (i==6) bad.Positions[2]=.1f;
        if (i==7) bad.Faces.push_back(bad.Faces[0]);
        if (i==8) bad.Seams.push_back(Model::Edge(0,2));
        if (i==9) width=0;
        bad.FaceMaterials.clear();
        bool rejected=false;
        try { Model::PreviewEdgeBevel(bad,edge,width); } catch(const std::runtime_error &) {rejected=true;}
        assert(rejected);
    }
    GameObject fresh("Default cube");
    auto solid=Model::Editable(fresh);
    Model::Polygonize(solid);
    const auto &face=solid.Faces.front();
    auto native=Model::PreviewEdgeBevel(solid,Model::Edge(face[0],face[1]),.1f);
    assert(native.Mesh.Faces.size()==7);
    StudioMesh tetra;
    tetra.Positions={0,0,0, 1,0,0, 0,1,0, 0,0,1};
    tetra.Faces={{0,2,1},{0,1,3},{1,2,3},{0,3,2}};
    auto diagonal=Model::PreviewEdgeBevel(tetra,Model::Edge(1,2),.1f);
    assert(diagonal.Mesh.Faces.size()==5 && diagonal.Mesh.Positions.size()==18);
    assert(diagonal.Mesh.UV.empty() && diagonal.Mesh.Colors.empty() && diagonal.Mesh.FaceMaterials.empty());
    std::cout << "PASS: selected bevel all cube edges, both windings, volume, attributes and atomic rejection\n";
}
static void TestKnife() {
    StudioMesh original;
    original.Positions={0,0,1, 2,0,1, 3,1,1, 1,3,1, 0,1,1};
    original.Faces={{0,1,2,3,4}};
    original.Seams={Model::Edge(0,1),Model::Edge(3,4)};
    original.FaceMaterials={7};
    original.UV={0,0, .5f,0, 1,.5f, .5f,1, 0,.5f};
    Model::FillVertexColors(original,{1,3},{.25f,.75f,.5f});
    Model::Triangulate(original);
    auto result=Model::PreviewKnife(original,Model::Edge(3,1));
    const auto &m=result.Mesh;
    assert(result.Lines.size()==1 && m.Faces.size()==2 && m.Indices.size()==9);
    assert((m.Faces[0]==std::vector<uint32_t>{1,2,3}));
    assert((m.Faces[1]==std::vector<uint32_t>{3,4,0,1}));
    assert((m.FaceMaterials==std::vector<uint32_t>{7,7}));
    assert(m.UV==original.UV && m.Colors==original.Colors && m.Seams==original.Seams &&
           m.Positions==original.Positions && original.Faces.size()==1);
    auto reverse=original;
    std::reverse(reverse.Faces[0].begin(),reverse.Faces[0].end());
    auto reversed=Model::PreviewKnife(reverse,Model::Edge(1,3));
    assert(reversed.Mesh.Faces.size()==2 && reversed.Mesh.Normals[2]<0);
    for(int kind=0;kind<9;++kind) {
        auto bad=original;
        auto edge=Model::Edge(1,3);
        if(kind==0) edge=Model::Edge(0,4);
        if(kind==1) edge=Model::Edge(1,1);
        if(kind==2) edge=Model::Edge(0,99);
        if(kind==3) bad.Positions[11]=1.1f;
        if(kind==4) bad.Positions[6]=.5f;
        if(kind==5) bad.Faces[0]={0,2,4,1,3};
        if(kind==6) {bad.Faces.push_back({1,2,3,4});bad.FaceMaterials.push_back(7);}
        if(kind==7) {bad.Faces.push_back({1,3,4});bad.FaceMaterials.push_back(7);}
        if(kind==8) {bad.Faces[0]={0,1,2,4};}
        const auto before=bad;
        bool rejected=false;
        try { Model::PreviewKnife(bad,edge); }
        catch (const std::runtime_error&) {rejected=true;}
        assert(rejected && before.Positions==bad.Positions && before.Faces==bad.Faces &&
               before.Indices==bad.Indices && before.UV==bad.UV && before.Colors==bad.Colors &&
               before.Seams==bad.Seams && before.FaceMaterials==bad.FaceMaterials);
    }
    std::cout << "PASS: exact knife diagonal, winding, attributes, ambiguity and atomic rejection\n";
}
static void TestVertexStroke() {
    StudioMesh original;
    original.Positions={0,0,0, 2,0,0, 1,.5f,0, 1,0,0, 1,1,0, 1,.25f,0};
    const std::set<uint32_t> mask={0,1,2,3,4};
    auto m=original;
    Model::StrokeVertexColors(m,mask,{0,1,1,0},{0,.5f,1},1.f,.5f);
    assert(m.Colors[0]==.5f && m.Colors[3]==.5f && m.Colors[6]==.75f &&
           m.Colors[9]==.5f && m.Colors[12]==1.f && m.Colors[15]==1.f);
    auto simple=original;
    Model::StrokeVertexColors(simple,mask,{0,1},{0,.5f,1},1.f,.5f);
    assert(m.Colors==simple.Colors);
    for(const auto &bad:std::vector<std::vector<uint32_t>>{{},{0,5},{0,99},std::vector<uint32_t>(257,0)}) {
        auto mesh=original;
        bool rejected=false;
        try {Model::StrokeVertexColors(mesh,mask,bad,{1,0,0},1.f,1.f);}
        catch(const std::runtime_error&) {rejected=true;}
        assert(rejected && mesh.Colors.empty());
    }
    assert(Model::VertexStrokeFits(250,8000) && !Model::VertexStrokeFits(251,8000));
    std::cout << "PASS: continuous polyline, closest influence, duplicate samples and stroke limits\n";
}
static void TestSelectedVertexColor() {
    StudioMesh m;
    m.Positions={0,0,0, 1,0,0, 0,1,0};
    m.Faces={{0,1,2}};m.UV={0,0,1,0,0,1};m.Seams={Model::Edge(0,1)};
    Model::Triangulate(m);
    auto before=m;
    Model::FillVertexColors(m,{0,2},{.2f,.4f,.8f});
    assert((m.Colors==std::vector<float>{.2f,.4f,.8f,1,1,1,.2f,.4f,.8f}));
    assert(m.Faces==before.Faces&&m.Positions==before.Positions&&m.Indices==before.Indices&&m.UV==before.UV&&m.Seams==before.Seams);
    Model::FillVertexColors(m,{1,2},{.3f,.6f,.9f});
    const auto colors=m.Colors;
    assert((colors==std::vector<float>{.2f,.4f,.8f,.3f,.6f,.9f,.3f,.6f,.9f}));
    for (int kind=0;kind<3;++kind) {
        bool rejected=false;
        try {
            auto selection=kind==0?std::set<uint32_t>{}:kind==1?std::set<uint32_t>{0,3}:std::set<uint32_t>{0};
            Model::FillVertexColors(m,selection,{1,kind==2?std::numeric_limits<float>::quiet_NaN():1.f,1});
        } catch (const std::runtime_error&) { rejected=true; }
        assert(rejected&&m.Colors==colors);
    }
}
int main(){
    TestInset();
    TestInsetRegion();
    TestSnap();
    TestProportionalMove();
    TestSelectedVertexColor();
    TestVertexStamp();
    TestVertexStroke();
    TestCutBorders();
    TestLoopCut();
    TestKnife();
    TestSelectedBevel();
    GameObject cube("Cube");auto mesh=Model::FromObject(cube);Model::Polygonize(mesh);assert(mesh.Faces.size()==6);Model::ToObject(cube,mesh);assert(std::abs(Volume(cube)-1)<1e-6);
    auto original=cube;StudioModifier array;array.Type=StudioModifier::Array;array.Offset[0]=2;Model::AddModifier(cube,array);assert(cube.Faces.size()==12&&cube.BaseMesh.Faces.size()==6);Model::ApplyModifiers(cube);assert(cube.Modifiers.empty());
    GameObject other("Other");other.Position[0]=.5f;auto u=Model::Boolean(original,other,0),d=Model::Boolean(original,other,1),i=Model::Boolean(original,other,2);assert(std::abs(Volume(u)-1.5)<1e-5&&std::abs(Volume(d)-.5)<1e-5&&std::abs(Volume(i)-.5)<1e-5);
    auto bevel=mesh;Model::Bevel(bevel,.1f);GameObject beveled("Beveled");Model::ToObject(beveled,bevel);std::cerr<<"bevel volume "<<Volume(beveled)<<"\n";assert(Volume(beveled)<1&&Volume(beveled)>.5);
    assert(std::abs(Volume(Model::Boolean(beveled,original,2))-Volume(beveled))<1e-5);
    auto extruded=mesh;Model::Extrude(extruded,{0},.4f);assert(extruded.Faces.size()==10);Model::Check(extruded);
    auto subdivided=mesh;Model::Subdivide(subdivided,1);assert(subdivided.Faces.size()==48);Model::Check(subdivided);
    bool failed=false;try{GameObject plane("Plane",MeshType::Plane);Model::Boolean(original,plane,0);}catch(const std::exception&){failed=true;}assert(failed);
    failed=false;try{auto invalid=mesh;invalid.Faces[0][0]=99999;Model::Check(invalid);}catch(const std::exception&){failed=true;}assert(failed);
    auto materialMesh=mesh;materialMesh.FaceMaterials.assign(materialMesh.Faces.size(),1);Model::Subdivide(materialMesh,1);assert(materialMesh.FaceMaterials.size()==materialMesh.Faces.size());for(auto material:materialMesh.FaceMaterials)assert(material==1);
    auto duplicate=mesh;uint32_t last=uint32_t(duplicate.Positions.size()/3);auto point=Model::Point(duplicate,0);duplicate.Positions.insert(duplicate.Positions.end(),{point.x,point.y,point.z});for(auto& v:duplicate.Faces[0])if(v==0)v=last;Model::Weld(duplicate,{0,last},.001f);assert(duplicate.Positions.size()==mesh.Positions.size());
    GameObject reflected=original;reflected.Scale[0]=-1;assert(std::abs(Volume(Model::Boolean(reflected,other,2))-.5)<1e-5);
    auto rejected=original;StudioModifier invalid;invalid.Count=-1;failed=false;try{Model::AddModifier(rejected,invalid);}catch(const std::exception&){failed=true;}assert(failed&&rejected.Modifiers.empty()&&rejected.Vertices==original.Vertices);
    // Reject invalid attributes and over-budget polygon output before triangulation.
    for (int kind = 0; kind < 4; ++kind) {
        auto bad = mesh;
        if (kind == 0) bad.Colors.assign(bad.Positions.size(), 2);
        if (kind == 1) {
            bad.Colors.assign(bad.Positions.size(), 1);
            bad.Colors[0] = std::numeric_limits<float>::quiet_NaN();
        }
        if (kind == 2) bad.UV.assign(bad.Positions.size() / 3 * 2, std::numeric_limits<float>::infinity());
        if (kind == 3) bad.Faces.assign(98, std::vector<uint32_t>(4096, 0));
        failed = false;
        try { Model::Check(bad); } catch (const std::runtime_error&) { failed = true; }
        assert(failed);
    }
    std::cout<<"PASS: polygon topology, modifier base preservation, closed bevel, extrude, Loop subdivision, CSG volumes and invalid input\n";
}

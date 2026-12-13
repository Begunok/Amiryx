#pragma once
static void CheckPlayerSlots() {
  CheckLua(R"(
    local ok,why=amiryx.save_slot(0,'editor')
    assert(ok==nil and why=='unavailable' and luaryx.load_slot(0)==nil)
  )");
#if defined(__linux__) || defined(__APPLE__)
  const std::string id(64,'a');
  const auto dir=ProjectFS::temp_directory_path()/("amiryx-player-"+std::to_string(std::random_device{}()));
  if(!ProjectFS::create_directory(dir)) throw std::runtime_error("Need a fresh save fixture");
  const auto root=ProjectFS::canonical(dir).u8string();
  assert(chmod(root.c_str(),0700)==0);
  assert(!PlayerSlots::Open(root,id)); // not a player
  g_PlayerMode=true;
  assert(!PlayerSlots::Open(root,"") && !PlayerSlots::Open("",id));
  assert(!PlayerSlots::Open(root+"/../"+dir.filename().u8string(),id));
  assert(!PlayerSlots::Open(root+std::string("\0hidden",7),id));
  assert(!PlayerSlots::Open(root,"../../project"));
  assert(!PlayerSlots::Open(root,std::string(64,'0')));
  assert(chmod(root.c_str(),0755)==0 && !PlayerSlots::Open(root,id));
  assert(chmod(root.c_str(),0700)==0);
  ProjectFS::create_directory_symlink(root,dir/"alias");
  assert(!PlayerSlots::Open(root+"/alias",id));
  ProjectFS::remove(dir/"alias");
  assert(ProjectFS::is_empty(dir));
#ifdef __APPLE__
  // An extended ACL is out of scope even on an otherwise private APFS root.
  const auto withAcl=root+"/AclCase";
  if(mkdir(withAcl.c_str(),0700)) throw std::runtime_error("Cannot create ACL fixture");
  RunMacTool({"/bin/chmod","+a","everyone deny writeextattr",withAcl});
  assert(!PlayerSlots::Open(withAcl,id));
  assert(ProjectFS::is_empty(ProjectFS::u8path(withAcl)));
  ProjectFS::remove(ProjectFS::u8path(withAcl));
#endif
  // No fallback or storage creation while another descriptor owns the root.
  {
    AssetDirectoryAnchor owner(root);
    assert(flock(owner.Descriptor,LOCK_EX|LOCK_NB)==0);
    assert(!PlayerSlots::Open(root,id));
    assert(ProjectFS::is_empty(dir));
  }
  assert(PlayerSlots::Open(root,id));
  CheckLua(R"(
    local function expect(reason,ok,err) assert(ok==nil and err==reason,err) end
    expect('invalid_slot',amiryx.save_slot(-1,'bad'))
    expect('invalid_slot',amiryx.load_slot(4294967296))
    expect('invalid_arguments',amiryx.save_slot('0','bad'))
    expect('invalid_arguments',amiryx.save_slot(1,{},'owner'))
    expect('invalid_arguments',amiryx.save_slot(1,1))
    expect('invalid_arguments',amiryx.load_slot(1,'../owner'))
    expect('too_large',amiryx.save_slot(0,string.rep('x',1048576)..'x'))
    expect('unavailable',amiryx.load_slot(15))
    assert(amiryx.save_slot(15,''))
    assert(amiryx.load_slot(15)=='')
    assert(amiryx.save_slot(0,'a\0b'))
    local value,why,v=luaryx.load_slot(0)
    assert(value=='a\0b' and why=='ok' and v==2)
    assert(amiryx.save_slot(0,'second'))
  )");
  const auto folder=ProjectFS::directory_iterator(dir/"Amiryx/saves")->path();
  std::ofstream(folder/"slot-0.sav",std::ios::binary)<<"broken";
  CheckLua(R"(
    local value,why,v=amiryx.load_slot(0)
    assert(value=='a\0b' and why=='recovered' and v==2)
  )");
  PlayerSlots::active->start=std::chrono::steady_clock::now();
  PlayerSlots::active->operations=8;
  CheckLua("local ok,why=amiryx.save_slot(0,'skip'); assert(ok==nil and why=='rate_limited')");
  PlayerSlots::active.reset();
  assert(PlayerSlots::Open(root,std::string(64,'b')));
  CheckLua("assert(amiryx.load_slot(0)==nil and amiryx.save_slot(0,'other'))");
  PlayerSlots::active.reset();
  assert(PlayerSlots::Open(root,id));
  CheckLua("assert(amiryx.load_slot(0)=='a\\0b')");
  PlayerSlots::active.reset();
  g_PlayerMode=false;
  ProjectFS::remove_all(dir);
  std::cout<<"PASS: player-only Lua slots, explicit private root and ID, binary recovery, bounds and isolation\n";
#endif
}

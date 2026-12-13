#pragma once
static void InstallLuaryxApi(lua_State* L){
  const char* profile=R"LUA(
local Entity={};Entity.__index=Entity
local function index(self) local i=object_index(self.id);if i<0 then error('Entity no longer exists: '..self.id,3) end;return i end
function Entity:position(...) if select('#',...)==0 then return get_position(index(self)) end;return set_position(index(self),...) end
function Entity:rotation(...) if select('#',...)==0 then return get_rotation(index(self)) end;return set_rotation(index(self),...) end
function Entity:scale(...) if select('#',...)==0 then return get_scale(index(self)) end;return set_scale(index(self),...) end
function Entity:velocity(...) if select('#',...)==0 then return get_velocity(index(self)) end;return set_velocity(index(self),...) end
function Entity:property(name,...) if select('#',...)==0 then return get_property(index(self),name) end;return set_property(index(self),name,...) end
function Entity:destroy() return remove_object(index(self)) end
luaryx={version='1.0',language='Lua 5.4'}
function luaryx.get(id) if object_index(id)<0 then return nil end;return setmetatable({id=id},Entity) end
function luaryx.create(name,kind) return luaryx.get(object_id(add_object(name,kind or 'cube'))) end
function luaryx.find(name) local ids=find_objects(name);if #ids>1 then error('Ambiguous name; use a stable entity ID',2) end;return ids[1] and luaryx.get(ids[1]) end
amiryx=luaryx
-- State lives only in the calling script. No wall clock or host callbacks.
local function finite(value)
    return type(value)=='number' and value > -math.huge and value < math.huge
end
local function timer(seconds)
    assert(finite(seconds) and seconds >= 0, 'Expected nonnegative finite seconds')
    local elapsed=0.0
    return function(dt)
        assert(finite(dt) and dt >= 0, 'Expected nonnegative finite dt')
        elapsed=math.min(seconds,elapsed+dt)
        local done=elapsed >= seconds
        return done and 1.0 or elapsed/seconds, done
    end
end
amiryx.timer=timer
function amiryx.tween(first,last,seconds)
    assert(finite(first) and finite(last), 'Expected finite tween endpoints')
    local step=timer(seconds)
    return function(dt)
        local t,done=step(dt)
        if done then return last,true end
        if t==0 or first==last then return first,false end
        return (1-t)*first+t*last,false
    end
end
)LUA";
  if(luaL_loadbufferx(L,profile,std::strlen(profile),"Amiryx Scripting API","t")!=LUA_OK||lua_pcall(L,0,0,0)!=LUA_OK)throw std::runtime_error("Cannot initialize Amiryx Scripting API");
}
static int l_require_module(lua_State* L){
  size_t n=0;const char* requested=luaL_checklstring(L,1,&n);if(!n||n>63||std::memchr(requested,'\0',n)||std::strstr(requested,"..")||std::strchr(requested,'/')||std::strchr(requested,'\\')||std::strchr(requested,':'))return luaL_error(L,"Invalid project module name");
  const char* code=nullptr;const char* filename=nullptr;
  {std::string name(requested,n);for(const auto& doc:g_Studio.Scripts)if(doc.Allocated&&doc.Module){std::string candidate=doc.Name;auto extension=candidate.find_last_of('.');if(extension!=std::string::npos)candidate.resize(extension);std::replace(candidate.begin(),candidate.end(),'/','.');if(candidate==name){code=doc.Code;filename=doc.Name;break;}}}
  if(!code)return luaL_error(L,"Project module not found: %s",requested);
  lua_getfield(L,LUA_REGISTRYINDEX,"luaryx.modules");lua_getfield(L,-1,requested);if(!lua_isnil(L,-1))return 1;lua_pop(L,1);
  lua_getfield(L,LUA_REGISTRYINDEX,"luaryx.loading");lua_getfield(L,-1,requested);bool cycle=lua_toboolean(L,-1)!=0;lua_pop(L,1);if(cycle)return luaL_error(L,"Cyclic project module: %s",requested);lua_pushboolean(L,1);lua_setfield(L,-2,requested);
  int status=luaL_loadbufferx(L,code,std::strlen(code),filename,"t");if(status==LUA_OK)status=lua_pcall(L,0,1,0);
  lua_pushnil(L);lua_setfield(L,-3,requested);if(status!=LUA_OK)return lua_error(L);
  if(lua_isnil(L,-1)){lua_pop(L,1);lua_pushboolean(L,1);}lua_pushvalue(L,-1);lua_setfield(L,-4,requested);return 1;
}
static void RunStudioScript(size_t index) {
  if (index>=g_Studio.Scripts.size() || !g_Studio.Scripts[index].Allocated) return;
  const auto &doc=g_Studio.Scripts[index];
  if (doc.Module) { AppendConsole("Use require() to load this module from an Amiryx script.\n"); return; }
  try { CheckScriptFilename(doc.Name); }
  catch (const std::exception &error) { AppendConsole(std::string(error.what())+"\n"); return; }
  InitLuaState();
  ExecuteLuaScript(doc.Code);
}

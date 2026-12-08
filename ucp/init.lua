local exports = {}

exports.enable = function(self, moduleConfig, globalConfig)
  local requireTable = require("OpenSHC.dll") -- loads the dll in memory and runs luaopen_OpenSHC

  -- Builds with OPENSHC_FIXES=ON return setFix/listFixes. Every fix starts enabled; moduleConfig.fixes can switch
  -- single fixes off by their key from src/core/FixList.hpp, e.g. fixes = { ["ucp2-legacy/ai_tethers"] = false }.
  if type(requireTable) == "table" and requireTable.setFix ~= nil and type(moduleConfig) == "table"
      and type(moduleConfig.fixes) == "table" then
    for key, value in pairs(moduleConfig.fixes) do
      if not requireTable.setFix(key, value and true or false) then
        log(WARNING, "OpenSHC: unknown fix key '" .. tostring(key) .. "'")
      end
    end
  end
end

exports.disable = function(self, moduleConfig, globalConfig) error("not implemented") end

return exports

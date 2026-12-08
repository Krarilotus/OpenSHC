local exports = {}

exports.enable = function(self, moduleConfig, globalConfig)
  local requireTable = require("OpenSHC.dll") -- loads the dll in memory and runs luaopen_OpenSHC

  -- Builds with OPENSHC_FIXES=ON return setFix/listFixes. Every fix starts at its default from src/core/FixList.hpp
  -- (bugs on, behaviour changes off); moduleConfig.fixes switches single fixes by key,
  -- e.g. fixes = { ["ucp2-legacy/ai_tethers"] = false, ["ucp2-legacy/ai_nosleep"] = true }.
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

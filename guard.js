// 轻栏 · 0.3x 倍率助手 | Copyright (C) 2026 umln | AGPL-3.0
// 在下方双引号内填写完整订阅名。留空、名称不匹配、动态订阅时原样返回。
// 只处理静态节点。应用前备份原有扩展脚本，撤销时恢复原脚本并重新应用。
function main(config, profileName) {
  var targetProfile = "";
  if (!targetProfile.trim() || profileName !== targetProfile) return config;
  if (!config || !Array.isArray(config.proxies) || !config.proxies.length ||
      (config["proxy-providers"] && Object.keys(config["proxy-providers"]).length)) return config;
  if (config["proxy-groups"] && !Array.isArray(config["proxy-groups"])) return config;
  if ((config["proxy-groups"] || []).some(function (g) {
    return !g || !Array.isArray(g.proxies) || (g.use && g.use.length) ||
        g["include-all"] || g["include-all-proxies"] || g["include-all-providers"];
  })) return config;
  var own = function(dict, key) { return Object.prototype.hasOwnProperty.call(dict, key); };
  function ok(name) {
    // 必须出现独立的 [0.3X] 标签。拒绝其他倍率、矛盾标签、没有标签或高倍率。
    if (typeof name !== "string") return false;
    var tag = /(?:\[\s*0\.30*\s*[xX×倍]\s*\]|【\s*0\.30*\s*[xX×倍]\s*】)/g;
    var rest = name.replace(tag, " ");
    return rest !== name && !/(?:[0-9]+(?:\.[0-9]+)?\s*[xX×倍]|[xX×]\s*[0-9]|倍率\s*[:：]?\s*[0-9]|[\[【]\s*[0-9]+(?:\.[0-9]+)?\s*[\]】])/.test(rest);
  }
  var nodes = Array.isArray(config.proxies) ? config.proxies : [];
  var groups = Array.isArray(config["proxy-groups"]) ? config["proxy-groups"] : [];
  var allow = Object.create(null), blocked = Object.create(null), group = Object.create(null);
  var reserved = /^(?:DIRECT|REJECT|REJECT-DROP|PASS|PASS-RULE|COMPATIBLE)$/;
  groups.forEach(function(g) { group[g.name] = true; });
  config.proxies = nodes.filter(function(p) {
    // 跳过链式代理，避免被允许的节点借道另一个未确认倍率的节点。
    if (p && ok(p.name) && !p["dialer-proxy"]) { allow[p.name] = true; return true; }
    if (p && typeof p.name === "string") blocked[p.name] = true;
    return false;
  });
  var none = config.proxies.length === 0;
  config["proxy-groups"] = groups.map(function(g) {
    var choices = (Array.isArray(g.proxies) ? g.proxies : []).filter(function(name) {
      return own(allow, name) || own(group, name) || reserved.test(name);
    });
    // 空组不能隐式使用其它节点或把原来的代理请求改走直连。
    if (none || !choices.length || (!choices.some(function(n) {return own(allow,n)||own(group,n);}) &&
        (g.proxies || []).some(function(n){return own(blocked,n);}))) {
      return { name:g.name, type:"select", proxies:["REJECT"] };
    }
    ["use", "include-all", "include-all-proxies", "include-all-providers", "empty-fallback"].forEach(function(k) { delete g[k]; });
    g.proxies = choices;
    return g;
  });
  // 当前规则均指向策略组或内置动作。若以后有规则直接引用被剔除的节点，显式拒绝。
  if (Array.isArray(config.rules)) {
    config.rules = config.rules.map(function(rule) {
      if (typeof rule !== "string") return rule;
      var parts = rule.split(","), i = parts.length - 1;
      while (i > 0 && /^(?:no-resolve|src|dst)$/.test(parts[i].trim())) --i;
      if (i > 0 && own(blocked, parts[i].trim())) parts[i] = "REJECT";
      return parts.join(",");
    });
  }
  return config;
}

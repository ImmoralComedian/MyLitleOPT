// Loaded once per system. Namespaces root every exported native allocation.
// Installation is synchronous from the Python launcher's perspective; no timers.
const systemModules = new Map();
rpc.exports = {
    async install(name, source) {
        if (systemModules.has(name)) throw Error('Duplicate adapter: ' + name);
        const namespace = await Script.load('/mylitleopt/' + name + '.js', source);
        systemModules.set(name, namespace);
        const result = await namespace.rpc.exports.ready();
        if (!result.installed) throw Error('Adapter not installed: ' + name);
        return result;
    }
};

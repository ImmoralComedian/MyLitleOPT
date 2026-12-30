"""System-scoped Frida runtimes; native adapters keep their original order."""
import hashlib
import json
from pathlib import Path
from compatibility import SegmentFailure

HERE = Path(__file__).resolve().parent
SYSTEMS = {
    'month173_economy': ('month173_economy',),
    'month173_network': ('month173_network',),
    'month173_targets': ('month173_targets',),
    'month173_indices': ('month173_indices',),
    'month173_effects': ('month173_effects',),
    'month173_decisions': ('month173_decisions',),
    'month173_country': ('month173_country',),
    'month173_ships': ('month173_ships',),
    'month173_matrix': ('month173_matrix',),

    'flagscan172': ('flagscan172',),
    'expiry172': ('expiry172',),
    'shipload172': ('shipload172',),

    'regen1652': ('regen1652',),
    'deadlines1651': ('deadlines1651',),
    'links165': ('links165',),
    'cooldowns165': ('cooldowns165',),
    'arrival165': ('arrival165',),
    'access1642': ('access1642',),
    'orders1642': ('orders1642',),
    'atlas164': ('atlas164',),
    'evade164': ('evade164',),
    'event1631': ('event1631',),
    'station163': ('station163',),
    'ministers162': ('ministers162',),
    'calendar1601': ('science1601','designation1601'),
    'production160': ('production160',),
    'projection156': ('job_projection156',),
    'fleet154': ('fleet_empty154',),
    'startup': ('filelist_collection',),
    'country_rules': ('monthly_policy', 'monthly_edicts', 'country_calendar'),
    'navigation': ('sector_bfs', 'access_cache', 'route_scratch', 'route_access',
                   'route_edge', 'route_validation', 'route_core', 'ai_reuse', 'relay_network', 'relay_budget'),
    'conditions': ('combined_and', 'system_membership', 'secondary_membership'),
    'modifiers': ('country_modifiers', 'modifier_accumulation', 'batch_modifier', 'modifier_numeric'),
    'population': ('job_system_sources', 'population_quarter', 'population_schedule',
                   'population_reuse', 'population_matrix', 'population_prepare',
                   'job_competition', 'population_core', 'assignment_incremental', 'machine_automod', 'biogenesis_growth'),
    'environment': ('fauna_schedule', 'aura_schedule', 'storm_schedule'),
    'interface': ('ui_tree', 'vivarium_ui', 'archive_ui', 'psionic_ui', 'fleet_icon_ui',
                  'ui_common', 'ui_layout', 'exhibit_rule', 'map_visibility', 'map_updates'),
    'diplomacy': ('community_diplomacy',),
    'combat': ('discarded_ship_list', 'combat_snapshot', 'planetary_combat', 'combat_core'),
    'workers': ('worker_wait',),
    'planning': ('ai_orders153', 'ai_decisions153'),
}
MEMBERSHIP = {member: system for system, members in SYSTEMS.items() for member in members}


def module_source(source, record):
    body = source.split(';\n', 1)[1]
    if hashlib.sha256(body.encode()).hexdigest() != record['body_sha256']:
        raise ValueError('Adapter changed; regenerate and verify its lifetime bindings')
    return 'const rpc={exports:{}};\n' + source + '\nexport {' + ','.join(record['roots'] + ['rpc']) + '};\n'


def validate_selection(names):
    families=(('population_core','population',('population_matrix','population_prepare','job_competition')),
              ('modifier_numeric','modifier',('modifier_accumulation','batch_modifier')),
              ('route_core','route',('route_scratch','route_access','route_edge','route_validation')),
              ('country_calendar','calendar',('monthly_policy','monthly_edicts')),
              ('combat_core','combat',('combat_snapshot','planetary_combat')))
    for combined,label,phases in families:
        if combined in names and names.intersection(phases):
            raise ValueError('Combined and independent '+label+' adapters cannot coexist')


def prepare(scripts, main_tid, records):
    validate_selection({name for name,_ in scripts})
    result = []
    seen = set()
    for name, source in scripts:
        if name in seen or name not in MEMBERSHIP:
            raise ValueError('Unknown or duplicate adapter: ' + name)
        seen.add(name)
        if name == 'sector_bfs':
            source = source.replace('"main_tid": 1,', '"main_tid": ' + str(main_tid) + ',', 1)
        result.append((name, MEMBERSHIP[name], module_source(source, records[name])))
    return result


def create_agent(session, agents):
    errors = []
    agent = session.create_script((HERE / 'system_loader.js').read_text(encoding='utf-8'))
    agent.on('message', lambda msg, data: errors.append(msg) if msg.get('type') == 'error' else None)
    agents.append(agent)
    agent.load()
    return agent, errors


def install_agents(session, scripts, main_tid, agents, *, records=None):
    if records is None:
        records = json.loads((HERE / 'system_bindings.json').read_text(encoding='utf-8'))
    prepared = prepare(scripts, main_tid, records)
    systems = {}
    installed = []
    for name, system, source in prepared:
        try:
            if system not in systems:
                systems[system] = create_agent(session, agents)
            agent, errors = systems[system]
            result = agent.exports_sync.install(name, source)
            if not result['installed'] or errors:
                raise RuntimeError(name + ': ' + str(errors))
        except Exception as error:
            # The owner must close the still-gated process. No attempt to keep
            # running with partially installed code or to unload live callbacks.
            raise SegmentFailure(name, error) from error
        installed.append(name)
    return installed


def selected_systems(names):
    return {system: [name for name in names if name in members]
            for system, members in SYSTEMS.items() if any(name in members for name in names)}

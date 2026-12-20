"""Independent adapters; no implicit requirement that the six mods coexist."""
from .script import Document

MODS={
 '1623423360':'UI Overhaul Dynamic',
 '2411818376':'! Dark Blue UI Remake',
 '2641256974':'! Dark Blue UI Universal Patch',
 '2409044128':'! Immersive Simple map UI !',
 '1993018111':'UI Overhaul Dynamic - Dark UI',
 '1780481482':'UI Overhaul Dynamic - Extended Topbar',
}

def detect(rows):
    return {row['id']:row for row in rows if row.get('id') in MODS}

def position(document,name,x,y):
    matches=[b for b in document.named(name) if b.key!='background']
    if len(matches)!=1: raise ValueError('Unexpected position widget: '+name)
    document.change(matches[0],'position',f'{{ x = {x} y = {y} }}')

def shift_up(document,name,amount):
    block=document.one(name,'containerWindowType') if name.endswith('_bg') else next(
        b for b in document.named(name) if b.key!='background')
    old=block.child('position')
    position(document,name,int(old.scalar('x')),int(old.scalar('y'))-amount)

def hide_previews(document):
    tanks=document.named('vivarium_tank','containerWindowType')
    if len(tanks)!=2:raise ValueError('Expected two vivarium tank containers')
    for block in [*tanks,document.one('critter_view','containerWindowType')]:
        document.change(block,'size','{ width = 0 height = 0 }')
        document.change(block,'clipping','yes')

def compact_details(document):
    names=['critter_details_bg','critter_category_by_rarity_icon','critter_name',
           'critter_species_name','critter_rarity_text','critter_age_text',
           'growth_countdown_text','breeding_status_text','cull_amount_text']
    for name in names:shift_up(document,name,334)
    background=document.one('critter_details_bg','containerWindowType')
    document.change(background,'size','{ width = 100% height = 249 }')
    button=document.one('cull_critter','buttonType')
    document.change(button,'position','{ x = 442 y = 131 }')
    document.change(button,'orientation','upper_left')

def build_layout(text):
    whole=Document(text)
    width=whole.one('discoveries_view','containerWindowType').child('size').scalar('width')
    scope=whole.one('vivarium_window','containerWindowType')
    document=Document(text[scope.start:scope.end])
    details=document.one('critter_details','containerWindowType').child('size').scalar('width')
    if width!='1560' or details!='640':raise ValueError('Unsupported UIOD layout dimensions')
    hide_previews(document)
    for name,x in [('vivarium_items_list',8),('vivarium_items_list_background',8),
                   ('critter_details',398),('vivarium_side',1054)]:position(document,name,x,8)
    for name in ['vivarium_info_bg','auto_cull_settings_button','culling_summary']:shift_up(document,name,390)
    side=document.one('vivarium_side','containerWindowType')
    capacity=next(b for b in document.named('tank_capacity') if side.start<b.start<side.end)
    old=capacity.child('position')
    document.change(capacity,'position',f'{{ x = {old.scalar("x")} y = 32 }}')
    compact_details(document)
    result=document.result()
    if Document(result).named_values()!=document.named_values():raise ValueError('Widget bindings changed')
    return text[:scope.start]+result+text[scope.end:]

def trim_resources(text,proven_missing,defined):
    document=Document(text); removed=0
    defined_folded={key.casefold() for key in defined}
    missing={key for key in proven_missing if key.casefold() not in defined_folded}
    for block in document.blocks:
        if block.key!='resources':continue
        tokens=document.tokens[block.opening+1:block.closing]
        if any(t.value in ('=','{','}') for t in tokens):raise ValueError('Unsupported resource list')
        for token in tokens:
            if token.value in missing:
                document.edits.append((token.start,token.end,'')); removed+=1
    return document.result(),removed

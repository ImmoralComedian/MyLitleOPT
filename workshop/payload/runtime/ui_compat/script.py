"""Span-preserving reader for the small Clausewitz data subset used by adapters."""
from collections import namedtuple
import re

LEX = re.compile(r'#[^\n]*|"(?:\\.|[^"\\])*"|[{}=]|[^\s{}="#]+')

Token=namedtuple('Token',('value','start','end'))

def tokenize(text):
    result=[]; end=0
    for match in LEX.finditer(text):
        if text[end:match.start()].strip(): raise ValueError('Unrecognized script text')
        end=match.end()
        if not match[0].startswith('#'): result.append(Token(match[0],match.start(),end))
    if text[end:].strip(): raise ValueError('Incomplete script token')
    return result

def pairs(tokens):
    stack=[]; result={}
    for i,token in enumerate(tokens):
        if token.value=='{': stack.append(i)
        elif token.value=='}':
            if not stack: raise ValueError('Unmatched closing brace')
            result[stack.pop()]=i
    if stack: raise ValueError('Unclosed script block')
    return result

class Block:
    def __init__(self,document,opening,closing):
        self.document=document; self.opening=opening; self.closing=closing
        tokens=document.tokens
        self.key=tokens[opening-2].value if opening>=2 and tokens[opening-1].value=='=' else None
        self.start=tokens[opening-2 if self.key else opening].start if opening>=0 else 0
        self.end=tokens[closing].end if closing<len(tokens) else len(document.text)

    def properties(self):
        tokens=self.document.tokens; i=self.opening+1
        while i<self.closing:
            if i+2>=self.closing or tokens[i+1].value!='=':
                i=self.document.mates.get(i,i)+1
                continue
            value=i+2; end=self.document.mates.get(value,value)
            if tokens[value].value in ('=','}'): raise ValueError('Missing property value')
            yield tokens[i].value,value,end
            i=end+1

    def property(self,key):
        table=getattr(self,'_properties180',None)
        if table is None:
            table={}
            for field,start,end in self.properties():
                table[field]=False if field in table else (start,end)
            self._properties180=table
        found=table.get(key)
        if found is False:raise ValueError('Duplicate property '+key)
        return found

    def scalar(self,key,default=None):
        span=self.property(key)
        if span is None:return default
        start,end=span
        if start!=end: raise ValueError('Expected scalar '+key)
        return self.document.tokens[start].value.strip('"')

    def child(self,key):
        span=self.property(key)
        if span is None or span[0] not in self.document.mates: raise ValueError('Missing block '+key)
        return Block(self.document,*span)

class Document:
    def __init__(self,text):
        self.text=text; self.tokens=tokenize(text); self.mates=pairs(self.tokens)
        # Tokens never change. Edits are queued separately and applied to the
        # original text only by result(). No name/position lives past this document.
        self._blocks180=None
        self._names180={}
        self.edits=[]

    @property
    def blocks(self):
        if self._blocks180 is None:
            self._blocks180=[Block(self,a,b) for a,b in sorted(self.mates.items())]
        return self._blocks180

    def named(self,name,kind=None):
        # A query restricted to a widget kind must not inspect other kinds.
        # Build privately, so an exception cannot publish a partial index.
        if kind not in self._names180:
            by_name={}
            for b in self.blocks:
                if kind is None or b.key==kind:
                    by_name.setdefault(b.scalar("name"),[]).append(b)
            if len(self._names180)<16:
                self._names180[kind]=by_name
        else:
            by_name=self._names180[kind]
        return list(by_name.get(name,()))

    def one(self,name,kind):
        found=self.named(name,kind)
        if len(found)!=1: raise ValueError('Unexpected widget count: '+name)
        return found[0]

    def named_values(self):
        return [b.scalar('name') for b in self.blocks if b.scalar('name') is not None]

    def change(self,block,key,value):
        span=block.property(key)
        if span:
            start,end=span
            self.edits.append((self.tokens[start].start,self.tokens[end].end,value))
        else:
            at=self.tokens[block.closing].start
            self.edits.append((at,at,'\n\t\t\t\t'+key+' = '+value+'\n'))

    def result(self):
        pieces=[]; previous=0
        for start,end,value in sorted(self.edits):
            if start<previous: raise ValueError('Overlapping edits')
            pieces.extend((self.text[previous:start],value)); previous=end
        return ''.join([*pieces,self.text[previous:]])

    def top_keys(self):
        if not hasattr(self,'_keys180'):
            self._keys180=frozenset(key for key,_,_ in Block(self,-1,len(self.tokens)).properties() if not key.startswith('@'))
        return set(self._keys180)

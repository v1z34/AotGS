#!/usr/bin/env python3
# parse_w3_objects.py — парсер файлов данных объектов WC3 (war3map.w3u/.w3t/.w3q)
# Формат ObjectData: версия, таблицы «оригинальных» и «новых» изменений,
# каждое изменение: 4-байтовый ID поля + тип (0=int,1=real,2=unreal,3=string) + значение.
import struct, sys, json

def read_str(data, pos):
    end = data.index(b'\x00', pos)
    return data[pos:end].decode('utf-8', errors='replace'), end + 1

def parse_table(data, pos, skip_level):
    entries = []
    n = struct.unpack_from('<I', data, pos)[0]; pos += 4
    for _ in range(n):
        oid = data[pos:pos+4].decode('ascii', errors='replace'); pos += 4
        cid = data[pos:pos+4].decode('ascii', errors='replace'); pos += 4
        mods = []
        nmods = struct.unpack_from('<I', data, pos)[0]; pos += 4
        for _ in range(nmods):
            mid = data[pos:pos+4].decode('ascii', errors='replace'); pos += 4
            vtype = struct.unpack_from('<I', data, pos)[0]; pos += 4
            if skip_level:                     # для w3q/w3a/w3d: level + column
                pos += 8
            if vtype == 0:
                val = struct.unpack_from('<i', data, pos)[0]; pos += 4
            elif vtype in (1, 2):
                val = round(struct.unpack_from('<f', data, pos)[0], 4); pos += 4
            elif vtype == 3:
                val, pos = read_str(data, pos)
            else:
                raise ValueError('неизвестный тип %d у поля %s @%d' % (vtype, mid, pos))
            pos += 4  # end-marker (id объекта) — пропускаем
            mods.append((mid, val))
        entries.append({'id': oid, 'cid': cid, 'mods': mods})
    return entries, pos

def parse_objectdata(path, skip_level=False):
    data = open(path, 'rb').read()
    pos = 0
    version = struct.unpack_from('<I', data, pos)[0]; pos += 4
    objects = {'version': version, 'orig': [], 'new': []}
    objects['orig'], pos = parse_table(data, pos, skip_level)
    objects['new'], pos = parse_table(data, pos, skip_level)
    if pos != len(data):
        print('ПРИМЕЧАНИЕ: не дочитано %d байт (возможно, мусор протектора в хвосте)' % (len(data) - pos))
    return objects

def parse_wts(path):
    trig = {}
    try:
        text = open(path, encoding='utf-8', errors='replace').read()
    except OSError:
        return trig
    for block in text.split('\n\n'):
        lines = [l for l in block.splitlines() if l.strip()]
        if not lines:
            continue
        first = lines[0].strip()
        if first.startswith('TRIGSTR_'):
            val = '\n'.join(lines[1:]).strip()
            trig[first] = val
    return trig

def resolve(value, wts):
    if isinstance(value, str) and value.startswith('TRIGSTR_'):
        return wts.get(value, value)
    return value

if __name__ == '__main__':
    what = sys.argv[1] if len(sys.argv) > 1 else 'items'
    if what == 'items':
        objs = parse_objectdata('/tmp/wc3out/war3map.w3t')
        key_fields = ['unam', 'udes', 'ubpa', 'ucos', 'uabi', 'utub', 'utpm', 'uclg', 'ubdf']
    elif what == 'abilities':
        objs = parse_objectdata('/tmp/wc3out/war3map.w3q', skip_level=True)
        key_fields = ['unam', 'utip', 'ucos', 'uabi', 'aher', 'alev']
    else:
        objs = parse_objectdata('/tmp/wc3out/war3map.w3u')
        key_fields = ['unam', 'uhpm', 'umpr', 'uamv', 'ua1d', 'ua1s', 'uac2', 'umvc', 'uaco', 'ulev', 'uclr', 'ua1b', 'ua1y']

    wts = parse_wts('/tmp/wc3out/war3map.wts')
    print('wts strings:', len(wts))
    print('version:', objs['version'], 'orig:', len(objs['orig']), 'new:', len(objs['new']))

    out = []
    for kind in ('new', 'orig'):
        for obj in objs[kind]:
            d = {m[0]: resolve(m[1], wts) for m in obj['mods']}
            entry = {'kind': kind, 'id': obj['cid'] if obj['cid'].strip('\x00') else obj['id'],
                     'base': obj['id']}
            entry.update({k: d[k] for k in key_fields if k in d})
            out.append(entry)

    json.dump(out, open('/tmp/wc3out/%s.json' % ('items' if what == 'items' else 'units'), 'w'),
              ensure_ascii=False, indent=1)
    print('written /tmp/wc3out/%s.json' % ('items' if what == 'items' else 'units'))
    # Превью первых 40
    for e in out[:40]:
        name = e.get('unam', '?')
        cost = e.get('ucos', e.get('uaco', ''))
        abi = e.get('uabi', e.get('ua1d', ''))
        print('  %-6s %-14s %-28s cost=%-5s abi=%s' % (e['kind'], e['id'], str(name)[:28], str(cost), str(abi)[:40]))

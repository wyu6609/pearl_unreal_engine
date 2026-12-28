import test from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'

const read = name => readFileSync(new URL('../Content/Pearl/Data/' + name, import.meta.url), 'utf8')
const source = name => readFileSync(new URL('../Source/Pearl/' + name, import.meta.url), 'utf8')
const groups = ['Drive', 'Body', 'Systems']
const { sections } = JSON.parse(read('Car.json'))
const key = ({ id, name }) => id + ':' + name
const expected = new Set(sections.map(key))
const catalog = new Map()

test('part catalogs provide readable English and Simplified Chinese text', () => {
  for (const group of groups) {
    const text = read('Parts-' + group + '.tsv')
    assert.doesNotMatch(text, /[\ufffd\ufeff\0]/u)
    for (const line of text.replace(/\r?\n$/, '').split(/\r?\n/)) {
      const fields = line.split('\t')
      assert.equal(fields.length, 8, line)
      const [id, name, en, zh, detail, detailZh, impact, impactZh] = fields
      const k = key({ id, name })
      assert.ok(!catalog.has(k), 'Duplicate ' + k)
      assert.ok(expected.has(k), 'Unknown ' + k)
      for (const field of fields) assert.ok(field.trim() && field === field.trim(), k)
      for (const field of [en, detail]) assert.match(field, /[a-zA-Z]/, k)
      for (const field of [zh, detailZh]) assert.match(field, /\p{Script=Han}/u, k)
      assert.notEqual(en, detail, k)
      assert.notEqual(zh, detailZh, k)
      assert.match(impact, /[a-zA-Z]/, k)
      assert.match(impactZh, /\p{Script=Han}/u, k)
      assert.notEqual(detail, impact, k)
      assert.notEqual(detailZh, impactZh, k)
      assert.ok(impact.length <= 115 && impactZh.length <= 45, 'Long impact text ' + k)
      assert.ok(detail.length <= 160 && detailZh.length <= 80, 'Long description ' + k)
      catalog.set(k, fields)
    }
  }
  for (const section of sections) {
    assert.ok(catalog.has(key(section)), 'No part text for ' + key(section))
  }
  assert.equal(catalog.size, expected.size)
})

function indicRows(name, columns) {
  const text = read(name)
  assert.doesNotMatch(text, /[\ufffd\ufeff\0]/u, name)
  return text.replace(/\r?\n$/, '').split(/\r?\n/).map((row, i) => {
    const fields = row.split('\t')
    const where = name + ' row ' + (i + 1)
    assert.equal(fields.length, columns, where)
    for (const value of fields) assert.ok(value.trim(), where)
    // Interface rows have one source key, part rows have an ID and internal name.
    const firstTranslation = columns === 3 ? 1 : 2
    for (let j = firstTranslation; j < columns; j += 2) {
      const [hi, bn] = fields.slice(j, j + 2)
      assert.match(hi, /\p{Script=Devanagari}/u, where)
      assert.doesNotMatch(hi, /\p{Script=Bengali}/u, where)
      assert.match(bn, /\p{Script=Bengali}/u, where)
      assert.doesNotMatch(bn, /\p{Script=Devanagari}/u, where)
    }
    return fields
  })
}

test('Hindi and Bangla part cards align with every source row and cover the car', () => {
  const seen = new Set()
  for (const group of groups) {
    const stem = 'Parts-' + group
    const rows = indicRows(stem + '.indic.tsv', 8)
    const base = read(stem + '.tsv').replace(/\r?\n$/, '').split(/\r?\n/)
    assert.equal(rows.length, base.length, stem)
    rows.forEach((fields, i) => {
      // LoadParts joins by row index before validating the two original key fields.
      assert.deepEqual(fields.slice(0, 2), base[i].split('\t', 2), stem + ' row ' + (i + 1))
      const k = key({ id: fields[0], name: fields[1] })
      assert.ok(!seen.has(k), 'Duplicate ' + k)
      seen.add(k)
      for (const field of fields) assert.equal(field, field.trim(), k)
      for (const offset of [2, 3]) {
        const card = [fields[offset], fields[offset + 2], fields[offset + 4]]
        assert.equal(new Set(card).size, 3, 'Repeated card text for ' + k)
        assert.ok(card[0].length <= 50 && card[1].length <= 160 && card[2].length <= 115, 'Long card for ' + k)
      }
    })
  }
  assert.deepEqual(seen, expected)
})

test('Hindi and Bangla cover the viewer, film, component inspector and controls', () => {
  const labels = new Set()
  for (const [en, hi, bn] of indicRows('Interface.indic.tsv', 3)) {
    assert.ok(!labels.has(en), 'Duplicate label ' + en)
    labels.add(en)
    // The HUD looks up the entire string, including leading spaces and shortcuts.
    const shortcut = en.match(/    (?:[A-Z]|Enter)$/)?.[0]
    if (shortcut) for (const value of [hi, bn]) assert.ok(value.endsWith(shortcut), en)
  }
  const required = new Set(['PART', 'WHY IT MATTERS'])
  for (const [, caption] of source('PearlChinese.h').matchAll(/\{\s*TEXT\("([^"]+)"\)\s*,/g)) {
    required.add(caption)
  }
  // Engine font names, readout formats, component IDs and symbols stay language-neutral.
  const neutral = new Set(['Regular', 'Bold', 'MG1', 'MG2', 'DC', 'AC', 'VPA + VPA2', 'W', 'S'])
  for (const file of ['PearlHUD.cpp', 'PearlFlow.h', 'PearlPartHUD.cpp']) {
    for (const [, caption] of source(file).matchAll(/TEXT\("([^"]+)"\)/g)) {
      if (/^ *[A-Z][ -~]*$/.test(caption) && !neutral.has(caption)) required.add(caption)
    }
  }
  assert.ok(required.size > 200, 'Expected the full set of localized HUD labels')
  for (const caption of required) assert.ok(labels.has(caption), 'Missing translation for ' + caption)
})

test('a shared name across different systems does not cause a lookup collision', () => {
  assert.ok(new Set(sections.map(s => s.name)).size < expected.size)
  assert.equal(new Set([...expected].map(k => k.toLowerCase())).size, expected.size)
})

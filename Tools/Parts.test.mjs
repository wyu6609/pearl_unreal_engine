import test from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'

const read = name => readFileSync(new URL('../Content/Pearl/Data/' + name, import.meta.url), 'utf8')
const { sections } = JSON.parse(read('Car.json'))
const key = ({ id, name }) => id + ':' + name
const expected = new Set(sections.map(key))
const catalog = new Map()

test('part catalogs provide readable English and Simplified Chinese text', () => {
  for (const group of ['Drive', 'Body', 'Systems']) {
    const text = read('Parts-' + group + '.tsv')
    assert.doesNotMatch(text, /[\ufffd\ufeff\0]/u)
    for (const line of text.replace(/\r?\n$/, '').split(/\r?\n/)) {
      const fields = line.split('\t')
      assert.equal(fields.length, 6, line)
      const [id, name, en, zh, detail, detailZh] = fields
      const k = key({ id, name })
      assert.ok(!catalog.has(k), 'Duplicate ' + k)
      assert.ok(expected.has(k), 'Unknown ' + k)
      for (const field of fields) assert.ok(field.trim() && field === field.trim(), k)
      for (const field of [en, detail]) assert.match(field, /[a-zA-Z]/, k)
      for (const field of [zh, detailZh]) assert.match(field, /\p{Script=Han}/u, k)
      assert.notEqual(en, detail, k)
      assert.notEqual(zh, detailZh, k)
      assert.ok(detail.length <= 160 && detailZh.length <= 80, 'Long description ' + k)
      catalog.set(k, fields)
    }
  }
  for (const section of sections) {
    assert.ok(catalog.has(key(section)), 'No part text for ' + key(section))
  }
  assert.equal(catalog.size, expected.size)
})

test('a shared name across different systems does not cause a lookup collision', () => {
  assert.ok(new Set(sections.map(s => s.name)).size < expected.size)
  assert.equal(new Set([...expected].map(k => k.toLowerCase())).size, expected.size)
})

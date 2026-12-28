// Check the files that actually ship, independent of Unreal and FFmpeg.
import { test } from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'

const read = path => readFileSync(new URL('../' + path, import.meta.url))
const file = path => read(path).toString('utf8').replace(/^\uFEFF/,'').replace(/\r/g,'').trim()
const asset = 'Content/Pearl/Data/Tour'
const published = 'Docs/Toyota-RAV4-XA50'
const chapters = file('Tools/Chapters.ffmeta').split('[CHAPTER]').slice(1)
const duration = 169

test('the menu and encoder address the same distinct narrations in order', () => {
  const menu = [...file('Source/Pearl/PearlLanguages.h').matchAll(/\{\s*TEXT\("([^"]+)"\),\s*TEXT\("([^"]+)"\),\s*TEXT\("([^"]+)"\),\s*TEXT\("([^"]+)"\)\s*}/g)]
  const movie = [...file('Tools/Render.ps1').matchAll(/Stem='([^']+)'/g)]
  assert.equal(menu.length, 5)
  for (const field of [1,2,3,4]) assert.equal(new Set(menu.map(entry=>entry[field])).size, menu.length)
  assert.equal(menu[0][1], 'en')
  assert.deepEqual(menu.map(entry=>entry[4]), movie.map(entry=>entry[1]))
  assert.match(menu.find(entry=>entry[4]==='Tour.zh')[2], /粤语/)
  assert.match(menu.find(entry=>entry[4]==='Tour.cmn')[2], /普通话/)
})

test('downloadable movie has five narrations and five corresponding subtitle tracks', () => {
  const movie = read(published + '.mp4')
  assert.equal(movie.toString('ascii', 4, 8), 'ftyp')
  const start = movie.indexOf('moov') - 4
  assert.ok(start > 0 && start < movie.indexOf('mdat'))
  const metadata = movie.toString('latin1', start, start + movie.readUInt32BE(start))
  assert.equal(metadata.match(/mp4a/g)?.length, 5)
  assert.equal(metadata.match(/tx3g/g)?.length, 5)
  assert.equal(metadata.match(/English/g)?.length, 2)
  for (const language of ['Cantonese', 'Mandarin']) {
    assert.equal(metadata.split(language).length-1, 2)
    assert.ok(metadata.includes('Simplified Chinese (' + language + ')'))
  }
  assert.match(metadata, /Hindi/)
  assert.match(metadata, /Bangla/)
  const header = metadata.indexOf('mvhd') + 4
  assert.equal(movie[start + header], 0)
  assert.equal(movie.readUInt32BE(start + header + 16) / movie.readUInt32BE(start + header + 12), duration)
})

test('Chapter boundaries form a continuous 169-second tour', () => {
  let end = 0
  assert.equal(chapters.length,9)
  for (const c of chapters) {
    assert.match(c,/TIMEBASE=1\/1000/)
    const start = Number(c.match(/START=(\d+)/)[1])
    assert.equal(start,end)
    end = Number(c.match(/END=(\d+)/)[1])
    assert(end>start)
  }
  assert.equal(end,duration*1000)
})

for (const [lang,audio,cc,expected] of [['English','','',52],['Cantonese','.zh','.zh-Hans',37],['Hindi','.hi','.hi-IN',53],['Bangla','.bn-BD','.bn-BD',53],['Mandarin','.cmn','.cmn-Hans',37]]) {
  test(lang + ' supports switching at a shared PCM sample index', () => {
    const wav = read(asset + audio + '.wav')
    assert.equal(wav.toString('ascii',0,4),'RIFF')
    assert.equal(wav.toString('ascii',8,12),'WAVE')
    const chunks = {}
    for (let off=12; off+8<=wav.length;) {
      const name = wav.toString('ascii',off,off+4)
      const length = wav.readUInt32LE(off+4)
      assert(off+8+length <= wav.length)
      chunks[name] = wav.subarray(off+8,off+8+length)
      off += 8 + length + (length&1)
    }
    const fmt = chunks['fmt ']
    assert.equal(fmt.readUInt16LE(0),1)
    assert.equal(fmt.readUInt16LE(2),2)
    assert.equal(fmt.readUInt32LE(4),48000)
    assert.equal(fmt.readUInt16LE(12),4)
    assert.equal(fmt.readUInt16LE(14),16)
    assert.equal(chunks.data.length,48000*4*duration)
    const yue = lang==='Mandarin' ? read(asset + '.zh.wav') : null
    const yueData = yue ? yue.indexOf('data') + 8 : 0
    for(const c of chapters) {
      const start = Number(c.match(/START=(\d+)/)[1])*192
      const end = Number(c.match(/END=(\d+)/)[1])*192
      const pcm = chunks.data.subarray(start,end)
      assert(pcm.some(x=>x!==0))
      if (yue) assert.ok(!pcm.equals(yue.subarray(yueData+start,yueData+end)), 'Duplicated Cantonese chapter at ' + start/192000 + ' s')
    }
  })
  test(lang + ' captions match the published file and do not overlap', () => {
    const text = file(asset + audio + '.srt')
    assert.equal(text,file(published + cc + '.srt'))
    const cues = text.split('\n\n')
    assert.equal(cues.length,expected)
    let end = 0
    function ms(stamp) {
      assert.match(stamp,/^00:[0-5]\d:[0-5]\d,\d{3}$/)
      const [,m,s,sub]=stamp.split(/[:,]/).map(Number)
      return m*60000+s*1000+sub
    }
    for(const [i,block] of cues.entries()) {
      const [number,timing,...lines] = block.split('\n')
      assert.equal(Number(number),i+1)
      const [a,b] = timing.split(' --> ').map(ms)
      assert(a>=end && a<b && b<=duration*1000, timing)
      end=b
      assert(lines.length && lines.every(l=>l.trim()))
      assert.doesNotMatch(lines.join(' '),/[\uFFFD]|\?{2}/)
      if (lang==='Cantonese' || lang==='Mandarin') assert.match(lines.join(' '),/\p{Script=Han}/u)
      if (lang==='Hindi') assert.match(lines.join(' '),/\p{Script=Devanagari}/u)
      if (lang==='Bangla') assert.match(lines.join(' '),/\p{Script=Bengali}/u)
    }
    // Each language gets a music-only hold after the answer to the red-light question.
    assert(end>166000 && end<=168800)
    const words=cues.at(-1).split('\n').slice(2).join(' ')
    assert.match(words,/pull away again|再次起步|आगे बढ़ाने|গাড়ি ছাড়তে/u)
    assert.match(chapters[8],/START=149000/)
  })
}

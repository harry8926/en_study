'use strict';
const { zipSync, strToU8 } = require('fflate');

function table({ test, students }) {
  const utc = (d) => (d ? d.toISOString().slice(0, 19).replace('T', ' ') : '');
  return [
    [
      'Test ID',
      'Class',
      'Test',
      'State',
      'Rank',
      'Student',
      'Attendance',
      'Start (UTC)',
      'End (UTC)',
      'Duration',
      'Status',
      'Score / 100',
    ],
    ...students.map((r) => [
      test.id,
      test.class_name,
      test.title,
      test.state,
      r.rank,
      r.student,
      r.attendance,
      utc(r.started_at),
      utc(r.ended_at),
      r.duration,
      r.timed_out ? 'Time expired - submitted' : r.stage,
      r.score,
    ]),
  ];
}
function csv(rows) {
  function quote(v) {
    let s = v == null ? '' : String(v);
    if (/^\s*[=+@-]/.test(s)) s = "'" + s;
    return '"' + s.replace(/"/g, '""') + '"';
  }
  return '\ufeff' + rows.map((row) => row.map(quote).join(',')).join('\r\n') + '\r\n';
}
// A single worksheet. Text is always an inline string, never a formula.
function xlsx(rows) {
  const main = 'http://schemas.openxmlformats.org/spreadsheetml/2006/main';
  const rel = 'http://schemas.openxmlformats.org/officeDocument/2006/relationships';
  const pkg = 'http://schemas.openxmlformats.org/package/2006';
  const type = 'application/vnd.openxmlformats-officedocument.spreadsheetml.';
  const link = (kind, target) =>
    strToU8(
      '<Relationships xmlns="' +
        pkg +
        '/relationships"><Relationship Id="rId1" Type="' +
        rel +
        '/' +
        kind +
        '" Target="' +
        target +
        '"/></Relationships>'
    );
  const xml = (s) =>
    String(s)
      .replace(/_x([0-9a-f]{4})_/gi, '_x005F_x$1_')
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;');
  const data = rows
    .map(
      (row) =>
        '<row>' +
        row
          .map((v) =>
            typeof v === 'number'
              ? '<c><v>' + v + '</v></c>'
              : '<c t="inlineStr"><is><t>' + xml(v == null ? '' : v) + '</t></is></c>'
          )
          .join('') +
        '</row>'
    )
    .join('');
  return Buffer.from(
    zipSync({
      '[Content_Types].xml': strToU8(
        '<Types xmlns="' +
          pkg +
          '/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>' +
          '<Override PartName="/xl/workbook.xml" ContentType="' +
          type +
          'sheet.main+xml"/><Override PartName="/xl/worksheets/sheet1.xml" ContentType="' +
          type +
          'worksheet+xml"/></Types>'
      ),
      '_rels/.rels': link('officeDocument', 'xl/workbook.xml'),
      'xl/workbook.xml': strToU8(
        '<workbook xmlns="' +
          main +
          '" xmlns:r="' +
          rel +
          '"><sheets><sheet name="Test report" sheetId="1" r:id="rId1"/></sheets></workbook>'
      ),
      'xl/_rels/workbook.xml.rels': link('worksheet', 'worksheets/sheet1.xml'),
      'xl/worksheets/sheet1.xml': strToU8(
        '<worksheet xmlns="' +
          main +
          '"><cols><col min="1" max="12" width="23" customWidth="1"/></cols><sheetData>' +
          data +
          '</sheetData><autoFilter ref="A1:L' +
          rows.length +
          '"/></worksheet>'
      ),
    })
  );
}

module.exports = { table, csv, xlsx };

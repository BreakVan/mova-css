const latin = require('./lacinka.cjs');
const assert = require('node:assert/strict');
for (const [source, expected] of [
  ['Беларуская лацінка', 'Biełaruskaja łacinka'],
  ['Гульня', 'Hulnia'], ['НАЛАДЫ', 'NAŁADY'], ['Браўзер сервераў', 'Braŭzier siervieraŭ'],
  ['ЗНАЙСЦІ СЕРВЕРЫ', 'ZNAJSCI SIERVIERY'], ['Людзі', 'Ludzi'],
  ['Мапа %s1: %name%\\n', 'Mapa %s1: %name%\\n'], ['Зброя', 'Zbroja'],
  ['З’явіцца', 'Zjavicca'], ['Хуткасць', 'Chutkasć'], ['Абранае','Abranaje'],
  ['Выбраць…','Vybrać…'], ['Фільтры','Filtry'], ['Сям’я','Siamja'],
  ['Загружаем…','Zahružajem…'], ['#GameUI_Options', '#GameUI_Options']
]) assert.equal(latin(source), expected, source);
console.log('PASS Belarusian Latin spelling and Source placeholders');

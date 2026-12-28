'use strict';

// Традыцыйная беларуская лацінка. Апрацоўваем толькі словы, а не ключы Source.
const letters = {
  а:'a', б:'b', в:'v', г:'h', д:'d', ж:'ž', з:'z', і:'i', й:'j', к:'k',
  л:'ł', м:'m', н:'n', о:'o', п:'p', р:'r', с:'s', т:'t', у:'u', ў:'ŭ',
  ф:'f', х:'ch', ц:'c', ч:'č', ш:'š', ы:'y', э:'e', ь:'', ґ:'g'
};
const vowels = {е:'e', ё:'o', ю:'u', я:'a'};
const soft = {з:'ź', л:'l', н:'ń', с:'ś', ц:'ć'};

function word(input) {
  const lower = input.toLowerCase();
  const caps = input.length > 1 && input === input.toUpperCase();
  return [...lower].map((c, i) => {
    const prev = lower[i-1], next = lower[i+1];
    let out = letters[c];
    if (/['’ʼ]/u.test(c)) return next === 'і' ? 'j' : '';
    if (vowels[c]) {
      const prefix = !prev || /[аеёіоуыэюяьўй'’ʼ]/u.test(prev) ? 'j' : prev === 'л' ? '' : 'i';
      out = prefix + vowels[c];
    } else if (c === 'л' && /[еёіяюь]/u.test(next)) {
      out = 'l';
    } else if (next === 'ь' && soft[c]) {
      out = soft[c];
    }
    if (out === undefined) throw Error('Невядомая літара ў слове ' + input);
    if (!out || input[i] === c) return out;
    return caps ? out.toUpperCase() : out[0].toUpperCase() + out.slice(1);
  }).join('');
}

function lacinka(text) {
  return text.replace(/\p{Script=Cyrillic}+(?:['’ʼ]\p{Script=Cyrillic}+)*/gu, word);
}

module.exports = lacinka;

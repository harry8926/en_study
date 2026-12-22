'use strict';
const { ensure } = require('../validation');

async function saveAvatar(db, uid, avatar) {
  if (avatar === undefined) return;
  ensure(typeof avatar === 'string' && (avatar === 'male' || avatar === 'female' ||
    (avatar.length <= 24576 && /^data:image\/jpeg;base64,\/9j\/[A-Za-z0-9+/]+={0,2}$/.test(avatar))),
    'Choose a default avatar or upload a smaller photo.');
  await db.execute(
    'INSERT INTO user_profiles(user_id,avatar) VALUES(?,?) ON DUPLICATE KEY UPDATE avatar=VALUES(avatar)',
    [uid, avatar]
  );
}
module.exports = { saveAvatar };

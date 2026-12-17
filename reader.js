(() => {
  if (location.origin !== expectedOrigin || decodeURI(location.pathname).replace(/\/$/, '').toLowerCase() !== expectedPath.toLowerCase()) return ['page'];
  const kick = location.hostname === 'kick.com';
  const authors = kick
    ? '[data-chat-entry="username"],.chat-entry-username,button[data-prevent-expand],button.font-bold,button[title]'
    : '[data-e2e="message-owner-name"],[data-e2e="comment-username"],[class*="UserName"],a[href*="/@"]';
  const rows = kick
    ? '[data-index],[data-chat-entry-id],.chat-entry,div[style*="--chatroom-font-size"]'
    : '[data-e2e="chat-message"],[data-e2e="comment-message"],.webcast-chatroom___item,.text-UIText1';
  const area = document.querySelector(kick ? '#channel-chatroom,#chatroom-messages,[data-testid="chat-messages"]' : '[data-e2e="chat-room"],[data-e2e="live-chat-room"],[class*="ChatRoom"],[class*="ChatMessageList"]');
  // TikTok puts rank labels (No.1, No.2 ...) in image alt text, decorated spans and plain text boxes.
  // Strip their nodes. Inside the viewer's own message text nothing is replaced.
  const rankLabel = /^(?:no[.．]?\s*|#\s*|(?:rank|level|lvl|lv)[. :#-]*)(?:\d+)[.!]?$/i;
  const rankText = /^no[.．]?\d+$/i;
  function stripDecorations(fragment) {
    const attrs = ['class', 'data-e2e', 'data-testid', 'src'];
    for (const el of fragment.querySelectorAll('*')) {
      const marker = attrs.map(key => el.getAttribute(key) || '').join(' ');
      const label = (el.getAttribute('alt') || el.getAttribute('aria-label') || el.getAttribute('title') || '').trim();
      if (/badge|medal|top[-_ ]?(?:gifter|viewer|rank)|user[-_ ]?(?:grade|level|rank)|fans?[-_ ]?(?:club|level|grade)|honou?r[-_ ]?(?:level|icon)/i.test(marker) ||
          (/^(IMG|SVG|BUTTON)$/i.test(el.tagName) || el.getAttribute('role') === 'img' || !!label) && rankLabel.test(label) ||
          rankText.test((el.textContent || '').replace(/\s+/g, ''))) el.remove();
    }
  }
  // Events (follow, subscription, gift) are rows the site writes itself, so they have no message box.
  // 0 chat, 1 follow, 2 subscription, 3 gift.
  function eventKind(text) {
    if (/^(?:followed|is following|started following|تابع|تابعت|بدأ متابعة|بدأت متابعة)/i.test(text)) return 1;
    if (/^(?:subscribed|just subscribed|resubscribed|has subscribed|اشترك|اشتركت|جدد|جدّد)/i.test(text)) return 2;
    if (/^(?:sent|gifted|has gifted|أرسل|أرسلت|أهدى|أهدت)/i.test(text)) return 3;
    return 0;
  }
  const candidates = (area || document).querySelectorAll(rows);
  const result = [area ? 'ready' : 'wait'];
  const first = !window.__cornerChatRows;
  const seen = window.__cornerChatRows ||= new WeakMap();
  for (const row of candidates) {
    if (Array.from(row.querySelectorAll(rows)).some(child => child.querySelector(authors)) || row.closest('[data-e2e="enter-message"]')) continue;
    const author = row.querySelector(authors);
    if (!author) continue;
    let name = (author.innerText || author.title || '').trim();
    if (!kick) {
      const cleanAuthor = author.cloneNode(true);
      stripDecorations(cleanAuthor);
      name = (cleanAuthor.textContent || author.title || '').trim();
    }
    const message = row.querySelector(kick ? '[data-chat-entry="content"],.chat-entry-content,span.font-normal' : '[data-e2e="comment-text"],[data-e2e="message-content"]');
    const content = document.createRange();
    if (message) content.selectNodeContents(message);
    else { content.selectNodeContents(row); content.setStartAfter(author); }
    const parts = content.cloneContents();
    if (!kick) stripDecorations(parts);
    for (const img of parts.querySelectorAll('img')) img.replaceWith(img.alt || '');
    let body = parts.textContent.replace(/^\s*[:：]\s*/, '').trim();
    if (!kick && !message) body = body.replace(/^no[.．]\s*\d+\s*/i, '').trim();
    if (!name || !body) continue;
    const kind = message ? 0 : eventKind(body);
    if (kind === 1) body = 'تابع القناة';
    result[0] = 'ready';
    const signature = [row.getAttribute('data-index'), name, body].join('\n');
    if (!first && seen.get(row) !== signature) result.push(name.slice(0,88), body.slice(0,516), String(kind));
    seen.set(row, signature);
  }
  if (result.length > 61) result.splice(1, result.length - 61);
  return result;
})()

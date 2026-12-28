# הגדרות בטלפון

הקליטה עובדת כך: קיצור באייפון שולח מייל לעצמך, והאפליקציה קוראת אותו מ-Gmail.

ההוראות מתאימות ל-iOS 27. שמות הכפתורים משתנים בין גרסאות.

## א. חיבור Gmail ל-claude.ai

1. ב-claude.ai נכנסים ל-Settings ואז ל-Connectors.
2. בוחרים Gmail, לוחצים Connect ומאשרים בחשבון Google שלך.

## ב. מייל באייפון

1. נכנסים ל-Settings, Apps, Mail, Mail Accounts.
2. מוודאים שאותו חשבון Gmail מוגדר שם, ושליחת מייל ממנו עובדת.

## ג. קיצור ל-SMS

1. בקיצורים (Shortcuts) יוצרים קיצור חדש ובוחרים את הטריגר Message.
2. בשדה Sender בוחרים את חברת האשראי, ובשדה Message Contains כותבים מילים
   שמופיעות בכל הודעת חיוב שלה ולא בהודעות אחרות, כמו קודי אימות.
   בישראכרט: `Isracard` ו-`אושרה עסקה`.
3. מכבים Confirm Before Run.
4. מוסיפים פעולה Send Email:
   - בשדה Recipients הכתובת שלך.
   - בשדה Subject: `[EXP] sms`
   - בשדה Message רק המשתנה Shortcut Input.
5. מכבים Show Compose Sheet ולוחצים Done.

## ד. קיצור ל-Apple Pay

1. יוצרים קיצור חדש ובוחרים את הטריגר Wallet (או Transaction).
2. מסמנים את הכרטיסים ומכבים Confirm Before Run.
3. מוסיפים Send Email: בשדה Recipients הכתובת שלך, בשדה Subject
   `[EXP] applepay`.
4. בשדה Message כותבים שתי שורות. כל ערך בוחרים מתוך Shortcut Input:

```
merchant: [Merchant]
amount: [Amount]
```

5. מכבים Show Compose Sheet ולוחצים Done.

## ה. ריצה כשהטלפון נעול

בכל אחד משני הקיצורים: כפתור המידע (i), ואז Privacy, ואז
Allow Running When Locked. אם האפשרות לא קיימת, מדלגים.

## ו. בדיקה

1. משנים זמנית את Sender לאדם שאתה מכיר.
2. מבקשים ממנו לשלוח: `אושרה עסקה ב-22/12 בסך 1.00 ש"ח בTEST.`
3. בודקים שהגיע מייל `[EXP] sms` עם טקסט ההודעה.
4. מחזירים את Sender לחברת האשראי.

אם ב-Message Contains כתוב נוסח אחר, ההודעה לניסיון צריכה לכלול אותו.

את Apple Pay בודקים רק בתשלום אמיתי. הרצה ידנית לא מעבירה נתונים.

## ז. הוספה למסך הבית

1. פותחים את קישור האפליקציה ב-Safari ומתחברים ל-claude.ai.
2. לוחצים Share ואז Add to Home Screen.
3. בפתיחה הראשונה מאשרים את הגישה ל-Gmail.

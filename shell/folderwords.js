.pragma library

// The pictures on Diggy's folders (images/emblems/): a folder whose name holds one of
// these words gets that picture, in whichever of the twenty languages of "New"
// (NewWords.qml) and Swedish the word is, whatever language Albatross is set to.
//
// A word counts as a whole word: "art" does not give "Party" a palette. One that ends
// in * also counts at the start of a word, so that "bild*" finds "Bilder" and
// "Semesterbilder" but "bil" still only finds "Bil". Words with spaces count when the
// folder's name has them in that order. Chinese and Japanese are written without
// spaces, so they count anywhere in the name. The first word in the name that is
// known decides, and at one place the longest wins. Capitals and accents do not
// matter (Música = musica). The first list a word is in keeps it.
//
// The words in Hausa, Telugu, Marathi, Bengali and Urdu are not yet checked by
// someone who speaks the language.

const lists = [
    ["documents", "documents|document|docs|doc|papers|paperwork"
        + "|dokument|dokumenten|handlingar|papper|dokumente|unterlagen"
        + "|documentos|documento|документы|документ|belgeler|belge|evrak|dokumanlar|dokumen|berkas"
        + "|tai lieu|takardu|takardun|مستندات|مستند|وثائق|دستاویزات|دستاویز|מסמכים|מסמך"
        + "|दस्तावेज़|दस्तावेज|कागदपत्रे|दस्तऐवज|নথি|ডকুমেন্ট|పత్రాలు|డాక్యుమెంట్లు"
        + "|文档|文件|文檔|ドキュメント|書類|文書"],
    ["screen", "desktop|screenshots|screenshot*|screen*"
        + "|skrivbord|skrivbordet|skärmbilder|skärmdump*|schreibtisch|bildschirmfotos"
        + "|bureau|captures d ecran|escritorio|capturas|area de trabalho|рабочий стол|скриншоты"
        + "|masaüstü|ekran goruntuleri|tangkapan layar|man hinh|anh chup|tebur"
        + "|سطح المكتب|لقطات|ڈیسک ٹاپ|اسکرین شاٹس|שולחן העבודה|צילומי מסך"
        + "|डेस्कटॉप|स्क्रीनशॉट|ডেস্কটপ|স্ক্রিনশট|డెస్క్‌టాప్|స్క్రీన్‌షాట్‌లు"
        + "|桌面|截图|截圖|デスクトップ|スクリーンショット"],
    ["pictures", "pictures|picture|pics|photos|photo*|images|image|imag*|img|wallpapers|wallpaper*"
        + "|photography|camera|dcim"
        + "|bilder|bild*|foton|foto*|fotografier|bakgrundsbilder|kamera|hintergrundbilder"
        + "|fonds d ecran|imagenes|fotos|fotografias|papel de parede|фото*|изображения|картинки|обои"
        + "|resimler|fotoğraflar|görseller|duvar kağıtları|gambar|hinh anh|hinh nen|hotuna|hoto"
        + "|صور|صورة|خلفيات|تصاویر|تصویریں|فوٹو|תמונות|צילומים"
        + "|तस्वीरें|चित्र|फ़ोटो|फोटो|चित्रे|ছবি|ছবিগুলো|చిత్రాలు|ఫోటోలు"
        + "|图片|照片|相片|圖片|壁纸|相册|写真|画像|ピクチャ|壁紙"],
    ["videos", "videos|video*|movies|movie|films|film|clips"
        + "|videor|videoklipp|filmer|filmklipp|filme|peliculas|pelis|filmes|видео|фильмы|кино"
        + "|videolar|filmler|phim|bidiyo|fina finai|فيديو|فيديوهات|أفلام|ویڈیوز|ویڈیو|فلمیں"
        + "|סרטונים|סרטים|וידאו|वीडियो|फ़िल्में|फिल्में|व्हिडिओ|चित्रपट|ভিডিও|সিনেমা"
        + "|వీడియోలు|సినిమాలు|视频|影片|电影|視頻|電影|ビデオ|動画|映画"],
    ["music", "music|audio|songs|sounds|podcasts|mp3"
        + "|musik|ljud|låtar|ljudfiler|lieder|musique|chansons|musica|canciones|musicas"
        + "|музыка|аудио|песни|müzik|şarkılar|ses|lagu|am nhac|nhac|waka|wakoki"
        + "|موسيقى|أغاني|صوتيات|موسیقی|گانے|מוזיקה|שירים|संगीत|गाने|गाणी|সংগীত|গান"
        + "|సంగీతం|పాటలు|音乐|音樂|歌曲|ミュージック|音楽"],
    ["downloads", "downloads|download*"
        + "|hämtningar|hämtade filer|hämtat|nedladdningar|nedladdat|heruntergeladen"
        + "|telecharg*|descargas|transferencias|загрузки|скачанное|indirilenler|indirmeler"
        + "|unduhan|tai xuong|zazzagewa|تنزيلات|ڈاؤن لوڈز|הורדות|डाउनलोड|ডাউনলোড|డౌన్‌లోడ్‌లు"
        + "|下载|下載|ダウンロード"],
    ["projects", "projects|project|projekt|projekte|projets|projet|proyectos|proyecto|projetos|projeto"
        + "|проекты|проект|projeler|proje|proyek|du an|ayyuka|ayyukan|مشاريع|مشروع"
        + "|منصوبے|پروجیکٹس|פרויקטים|परियोजनाएँ|प्रोजेक्ट|प्रकल्प|প্রকল্প|ప్రాజెక్టులు"
        + "|项目|項目|工程|プロジェクト"],
    ["work", "work|job|jobs|business|office|company|clients|customers"
        + "|jobb|jobbet|arbete|arbetet|företag|firma|kunder|kontor|kontoret"
        + "|arbeit|beruf|büro|geschäft|kunden|travail|boulot|entreprise"
        + "|trabajo|empresa|negocio|negocios|oficina|clientes|trabalho|escritorio"
        + "|работа|бизнес|офис|клиенты|işler|şirket|ofis|müşteriler"
        + "|kerja|pekerjaan|kantor|bisnis|usaha|cong viec|kinh doanh|aiki|kasuwanci"
        + "|عمل|شركة|أعمال|کام|کاروبار|دفتر|עבודה|עסקים|משרד"
        + "|काम|कार्य|व्यवसाय|ऑफिस|कार्यालय|কাজ|ব্যবসা|অফিস|పని|వ్యాపారం|ఆఫీసు"
        + "|工作|公司|商务|業務|办公|仕事|会社|ビジネス"],
    ["personal", "personal|personligt|personlig|eget|persönlich|eigene|personnel|perso|pessoal"
        + "|личное|личные|kişisel|pribadi|ca nhan|na kaina|شخصي|شخصية|ذاتی|אישי"
        + "|व्यक्तिगत|वैयक्तिक|ব্যক্তিগত|వ్యక్తిగత|个人|個人"],
    ["friends", "friends|friend|buddies|mates|vänner|kompisar|polare|freunde|freundinnen"
        + "|amis|copains|amigos|amigas|друзья|arkadaş*|teman|sahabat|ban be|abokai"
        + "|أصدقاء|دوست|احباب|חברים|दोस्त|मित्र|मैत्रिणी|বন্ধু|বন্ধুরা|స్నేహితులు|朋友|友達|友人"],
    ["family", "family|kids|children|baby|mom|mum|dad|parents|grandma|grandpa|relatives"
        + "|familj|familjen|barn|barnen|bebis|mamma|pappa|föräldrar|mormor|farmor|morfar|farfar"
        + "|familie|kinder|eltern|mama|papa|oma|opa|famille|enfants|maman"
        + "|familia|hijos|niños|padres|abuela|abuelo|família|filhos|crianças|mãe|pai|pais|avó"
        + "|семья|дети|мама|папа|родители|aile|çocuklar|anne|baba|keluarga|anak|ibu|ayah"
        + "|gia dinh|con cai|iyali|yara|عائلة|أسرة|أطفال|خاندان|بچے|گھر والے|משפחה|ילדים"
        + "|परिवार|बच्चे|कुटुंब|मुले|পরিবার|বাচ্চা|కుటుంబం|పిల్లలు|家庭|家人|孩子|家族|子供|子ども"],
    ["travel", "travel|travels|trips|trip|vacation|vacations|holiday|holidays|journey"
        + "|resor|resa|resan|semest*|utflykter|utlandsresa|reisen|reise|urlaub|ferien"
        + "|voyages|voyage|vacances|viajes|viaje|vacaciones|viagens|viagem|férias"
        + "|путешествия|поездки|отпуск|seyahat|gezi|geziler|tatil|perjalanan|liburan|wisata"
        + "|du lich|tafiya|hutu|سفر|رحلات|سفريات|عطلة|چھٹیاں|טיולים|נסיעות|חופשה"
        + "|यात्रा|छुट्टियाँ|प्रवास|सहल|ভ্রমণ|ছুটি|ప్రయాణం|యాత్రలు|旅行|旅游|旅遊|度假|休暇"],
    ["finance", "finance|finances|financial|money|budget|budgets|invoices|invoice|receipts|receipt"
        + "|taxes|tax|bank|banking|bills|expenses|salary|payslips"
        + "|ekonomi|ekonomin|pengar|fakturor|faktura|kvitton|kvitto|skatt|skatter|deklaration"
        + "|deklarationer|banken|räkningar|lön|lönebesked"
        + "|finanzen|geld|rechnungen|rechnung|quittungen|belege|steuer|steuern|gehalt"
        + "|argent|factures|facture|reçus|impôts|banque|salaire"
        + "|finanzas|dinero|presupuesto|facturas|recibos|impuestos|banco|nómina"
        + "|finanças|dinheiro|orçamento|faturas|impostos"
        + "|финансы|деньги|бюджет|счета|квитанции|чеки|налоги|банк"
        + "|finans|para|bütçe|faturalar|fatura|makbuzlar|vergi|vergiler|banka"
        + "|keuangan|uang|anggaran|faktur|tagihan|kwitansi|pajak"
        + "|tai chinh|hoa don|ngan sach|thue|ngan hang|kudi|kasafin kudi|haraji|rasit|banki"
        + "|مالية|أموال|ميزانية|فواتير|إيصالات|ضرائب|بنك"
        + "|مالیات|رقم|بجٹ|رسیدیں|ٹیکس|بینک|כספים|תקציב|חשבוניות|קבלות|מסים|בנק"
        + "|वित्त|पैसा|बजट|बिल|रसीदें|टैक्स|बैंक|पैसे|पावत्या|बँक"
        + "|অর্থ|টাকা|বাজেট|চালান|রসিদ|ব্যাংক|ఆర్థికం|డబ్బు|బడ్జెట్|బిల్లులు|రసీదులు|పన్నులు|బ్యాంకు"
        + "|财务|財務|预算|发票|收据|税务|银行|账单|お金|予算|請求書|領収書|税金|銀行"],
    ["school", "school|schools|education|university|uni|college|homework|courses|course|studies"
        + "|study|classes|lessons|exams"
        + "|skola|skolan|skolarbete|utbildning|plugg|plugget|universitet|universitetet|högskola"
        + "|kurs|kurser|läxor|studier|prov|gymnasiet|gymnasium"
        + "|schule|ausbildung|bildung|universität|studium|kurse|hausaufgaben"
        + "|école|éducation|université|fac|cours|devoirs|études"
        + "|escuela|colegio|educación|universidad|clases|cursos|deberes|estudios"
        + "|escola|educação|universidade|faculdade|aulas|estudos"
        + "|школа|учеба|образование|университет|курсы|уроки"
        + "|okul|eğitim|üniversite|dersler|ödevler|sekolah|pendidikan|kuliah|universitas|kursus"
        + "|truong hoc|giao duc|dai hoc|bai tap|makaranta|ilimi|jami a"
        + "|مدرسة|تعليم|جامعة|دراسة|اسکول|تعلیم|یونیورسٹی|پڑھائی"
        + "|בית ספר|לימודים|אוניברסיטה|שיעורים"
        + "|स्कूल|विद्यालय|शिक्षा|पढ़ाई|कॉलेज|शाळा|शिक्षण|अभ्यास"
        + "|স্কুল|বিদ্যালয়|শিক্ষা|পড়াশোনা|పాఠశాల|విద్య|చదువు|కాలేజీ"
        + "|学校|學校|教育|大学|课程|作业|学习|授業|宿題"],
    ["books", "books|book|ebooks|ebook|reading|library|manuals|manual|guides|handbooks|novels|comics"
        + "|böcker|bok|läsning|bibliotek|manualer|bruksanvisningar|instruktioner|handböcker|romaner"
        + "|bücher|buch|lesen|bibliothek|handbücher|anleitungen"
        + "|livres|livre|lecture|bibliothèque|manuels|notices|romans"
        + "|libros|libro|lectura|biblioteca|manuales|novelas|livros|livro|leitura|manuais"
        + "|книги|книга|чтение|библиотека|инструкции|руководства"
        + "|kitaplar|kitap|okuma|kütüphane|kılavuzlar|buku|bacaan|perpustakaan|panduan"
        + "|sach|doc sach|thu vien|huong dan|littattafai|littafi|karatu"
        + "|كتب|كتاب|قراءة|مكتبة|أدلة|کتابیں|کتاب|مطالعہ|ספרים|ספר|קריאה|מדריכים"
        + "|पुस्तकें|किताबें|पढ़ना|मैनुअल|पुस्तके|वाचन|বই|পড়া|పుస్తకాలు|చదవడం"
        + "|书籍|書籍|图书|电子书|阅读|说明书|手册|読書|マニュアル|説明書"],
    ["writing", "writing|writings|notes|note|texts|drafts|journal|diary|stories|poems"
        + "|skrivande|skrivet|texter|anteckningar|utkast|dagbok|berättelser|dikter"
        + "|schreiben|notizen|texte|entwürfe|tagebuch|gedichte"
        + "|écriture|textes|brouillons|poèmes|escritura|notas|textos|borradores|diario|cuentos|poemas"
        + "|escrita|rascunhos|diário|contos"
        + "|заметки|тексты|записи|черновики|дневник|стихи"
        + "|yazılar|notlar|metinler|taslaklar|günlük|şiirler|tulisan|catatan|teks|draf|puisi"
        + "|ghi chu|van ban|nhat ky|rubutu|bayanai"
        + "|كتابة|ملاحظات|نصوص|مسودات|مذكرات|تحریر|نوٹس|تحریریں|כתיבה|הערות|טקסטים|טיוטות|יומן"
        + "|लेखन|नोट्स|टिप्पणियाँ|नोंदी|टिपा|লেখা|নোট|రచన|నోట్స్|గమనికలు"
        + "|写作|寫作|笔记|筆記|草稿|日记|メモ|ノート|執筆|日記|下書き"],
    ["design", "design|designs|art|artwork|graphics|graphic|icons|illustrations|drawings|sketches|logos|ui|ux"
        + "|konst|grafik|ikoner|illustrationer|teckningar|skisser|ritningar|logotyper"
        + "|kunst|grafiken|symbole|zeichnungen|skizzen"
        + "|graphisme|graphiques|icônes|dessins|croquis"
        + "|diseño|arte|gráficos|iconos|dibujos|bocetos|ilustraciones|ícones|desenhos|ilustrações"
        + "|дизайн|искусство|графика|иконки|рисунки|эскизы"
        + "|tasarım|sanat|grafikler|ikonlar|simgeler|çizimler|desain|seni|grafis|ikon|sketsa|ilustrasi"
        + "|thiet ke|nghe thuat|do hoa|bieu tuong|zane"
        + "|تصميم|تصاميم|فن|فنون|رسومات|أيقونات|ڈیزائن|آرٹ|گرافکس"
        + "|עיצוב|אמנות|גרפיקה|אייקונים|ציורים"
        + "|डिज़ाइन|डिजाइन|कला|ग्राफिक्स|आइकन|डिझाइन|নকশা|ডিজাইন|শিল্প|আইকন|డిజైన్|కళ|గ్రాఫిక్స్"
        + "|设计|設計|美术|艺术|图标|插画|デザイン|アート|美術|アイコン|イラスト"],
    ["fonts", "fonts|font|typefaces|typography|typsnitt|teckensnitt|schriftarten|schriften"
        + "|polices|fuentes|tipografías|fontes|шрифты|yazı tipleri|fontlar|jenis huruf|fon"
        + "|phong chu|خطوط|فونٹس|גופנים|फ़ॉन्ट|फॉन्ट|ফন্ট|ఫాంట్లు|字体|字體|フォント"],
    ["code", "code|coding|src|source|development|dev|programming|software|scripts|repos|repositories|git"
        + "|kod|koden|utveckling|programmering|mjukvara|programvara|skript"
        + "|quellcode|entwicklung|programmierung|skripte"
        + "|développement|programmation|logiciels|logiciel"
        + "|código|desarrollo|programación|desenvolvimento|programação"
        + "|код|разработка|программирование|исходники"
        + "|kodlar|yazılım|geliştirme|programlama|kode|pengembangan|pemrograman|perangkat lunak"
        + "|ma nguon|lap trinh|phan mem|manhaja"
        + "|برمجة|كود|برمجيات|تطوير|کوڈ|پروگرامنگ|سافٹ ویئر|קוד|פיתוח|תכנות|תוכנה"
        + "|कोड|प्रोग्रामिंग|सॉफ्टवेयर|কোড|প্রোগ্রামিং|সফটওয়্যার|కోడ్|ప్రోగ్రామింగ్"
        + "|代码|代碼|源码|编程|开发|软件|コード|ソース|プログラミング|開発|ソフトウェア"],
    ["games", "games|game|gaming|saves|steam|spel|spelen|sparfiler|spiele|spiel|jeux|jeu"
        + "|juegos|juego|jogos|jogo|игры|игра|oyunlar|oyun|permainan|tro choi|wasanni|wasa"
        + "|ألعاب|العاب|کھیل|گیمز|משחקים|खेल|गेम्स|खेळ|খেলা|গেম|ఆటలు|గేమ్స్|游戏|遊戲|ゲーム"],
    ["archive", "archive|archives|archived|backup|backups|old|older|attic"
        + "|arkiv|arkivet|säkerhetskopior|säkerhetskopia|gammalt|gamla|äldre"
        + "|archiv|sicherung|sicherungen|alt|alte|sauvegarde|sauvegardes|ancien|anciens|vieux"
        + "|archivado|respaldo|copia de seguridad|copias de seguridad|viejo|antiguo"
        + "|copia de seguranca|antigo|antigos|velho"
        + "|архив|резервные копии|бэкап|старое|arşiv|yedek|yedekler|eski|arsip|cadangan|lama"
        + "|luu tru|sao luu|ajiya|tsofaffi"
        + "|أرشيف|نسخ احتياطي|قديم|آرکائیو|بیک اپ|پرانا|ארכיון|גיבוי|גיבויים|ישן"
        + "|पुराना|बैकअप|आर्काइव|जुने|बॅकअप|আর্কাইভ|ব্যাকআপ|পুরানো|ఆర్కైవ్|బ్యాకప్|పాతవి"
        + "|归档|歸檔|档案|备份|備份|アーカイブ|バックアップ"],
    ["home", "home|house|household|apartment|renovation"
        + "|hem|hemmet|huset|hus|bostad|lägenhet|hushåll|renovering|villa|stugan|sommarstugan"
        + "|zuhause|haus|wohnung|haushalt|renovierung|maison|appartement|logement"
        + "|casa|hogar|piso|apartamento|lar|дом|квартира|дача|ev|evim|daire|rumah|nha|nha cua|gida"
        + "|منزل|بيت|شقة|گھر|مکان|בית|דירה|घर|मकान|বাড়ি|ঘর|ఇల్లు|家居|房子|住房|住まい|自宅"],
    ["nature", "garden|gardening|nature|plants|flowers|trees|outdoors|landscapes|landscape"
        + "|trädgård|trädgården|natur|naturen|växter|blommor|odling|skog|skogen"
        + "|garten|pflanzen|blumen|jardin|plantes|fleurs|naturaleza|plantas|flores|jardim|natureza"
        + "|сад|природа|растения|цветы|bahçe|doğa|bitkiler|çiçekler"
        + "|kebun|taman|alam|tanaman|bunga|vuon|thien nhien|cay coi|lambu|yanayi|tsirrai|furanni"
        + "|حديقة|طبيعة|نباتات|زهور|باغ|فطرت|پودے|پھول|גינה|טבע|צמחים|פרחים"
        + "|बगीचा|प्रकृति|पौधे|फूल|बाग|निसर्ग|झाडे|फुले|বাগান|প্রকৃতি|গাছ|ফুল"
        + "|తోట|ప్రకృతి|మొక్కలు|పువ్వులు|花园|花園|自然|植物|园艺|ガーデニング"],
    ["food", "recipes|recipe|food|cooking|baking|meals|kitchen"
        + "|recept|mat|maten|matlagning|bakning|middagar|kök|rezepte|rezept|essen|kochen|backen"
        + "|recettes|recette|cuisine|nourriture|recetas|receta|comida|cocina|receitas|receita|culinária"
        + "|рецепты|еда|кулинария|tarifler|yemek|yemekler|resep|makanan|masakan"
        + "|cong thuc|mon an|nau an|abinci|girke girke"
        + "|وصفات|طعام|طبخ|أكل|ترکیبیں|کھانا|کھانے|מתכונים|אוכל|בישול"
        + "|व्यंजन|रेसिपी|खाना|भोजन|पाककृती|जेवण|রেসিপি|খাবার|রান্না|వంటకాలు|ఆహారం|వంట"
        + "|食谱|食譜|菜谱|美食|烹饪|レシピ|料理|食べ物"],
    ["health", "health|medical|doctor|hospital|medicine|healthcare|dental"
        + "|hälsa|vård|sjukvård|sjukhus|läkare|medicin|tandläkare|gesundheit|medizin|arzt|krankenhaus"
        + "|santé|médical|médecin|hôpital|salud|médico|medicina|saúde"
        + "|здоровье|медицина|врач|больница|sağlık|doktor|hastane"
        + "|kesehatan|dokter|medis|rumah sakit|suc khoe|y te|benh vien|lafiya|asibiti"
        + "|صحة|طبي|مستشفى|صحت|طبی|ہسپتال|בריאות|רפואה|רפואי"
        + "|स्वास्थ्य|सेहत|चिकित्सा|अस्पताल|आरोग्य|वैद्यकीय|दवाखाना|স্বাস্থ্য|চিকিৎসা|হাসপাতাল"
        + "|ఆరోగ్యం|వైద్యం|ఆసుపత్రి|健康|医疗|醫療|医院|医療|病院"],
    ["sports", "sports|sport|fitness|training|workouts|workout|gym|football|soccer|running|exercise"
        + "|idrott|träning|fotboll|löpning|motion|fußball|laufen|entraînement|foot"
        + "|deporte|deportes|entrenamiento|gimnasio|fútbol|esporte|esportes|desporto|treino|futebol"
        + "|спорт|тренировки|фитнес|футбол|spor|antrenman|futbol|olahraga|latihan|sepak bola"
        + "|the thao|tap luyen|bong da|motsa jiki"
        + "|رياضة|تمارين|كرة القدم|ورزش|فٹ بال|ספורט|כושר|אימונים|כדורגל"
        + "|खेलकूद|व्यायाम|फिटनेस|क्रीडा|খেলাধুলা|ব্যায়াম|ফুটবল|క్రీడలు|వ్యాయామం"
        + "|运动|運動|体育|健身|足球|スポーツ|フィットネス|サッカー"],
    ["animals", "animals|animal|pets|pet|dogs|dog|cats|cat|horses|horse|wildlife|birds"
        + "|djur|djuren|husdjur|hund|hundar|katt|katter|häst|hästar|fåglar"
        + "|tiere|haustiere|hunde|katze|katzen|pferde|vögel|animaux|chiens|chats|chevaux|oiseaux"
        + "|animales|mascotas|perros|gatos|caballos|animais|cães|cavalos"
        + "|животные|питомцы|собаки|кошки|hayvanlar|köpek|kedi|kediler|hewan|binatang|anjing|kucing"
        + "|dong vat|meo|dabbobi|kare|mage"
        + "|حيوانات|كلاب|قطط|جانور|پالتو|کتے|بلیاں|חיות|בעלי חיים|כלבים|חתולים"
        + "|जानवर|पशु|कुत्ते|बिल्ली|प्राणी|कुत्रे|मांजर|প্রাণী|পশু|কুকুর|বিড়াল"
        + "|జంతువులు|కుక్కలు|పిల్లులు|动物|動物|宠物|寵物|ペット"],
    ["science", "research|science|sciences|lab|experiments|thesis|physics|chemistry|biology"
        + "|forskning|vetenskap|labb|experiment|avhandling|fysik|kemi|biologi"
        + "|forschung|wissenschaft|labor|experimente|recherche|labo|expériences"
        + "|investigación|ciencia|ciencias|laboratorio|pesquisa|ciência|investigação"
        + "|исследования|наука|лаборатория|araştırma|bilim|deneyler|penelitian|riset|sains"
        + "|nghien cuu|khoa hoc|bincike|kimiyya"
        + "|بحث|أبحاث|علوم|تحقیق|سائنس|מחקר|מדע|शोध|अनुसंधान|विज्ञान|संशोधन|গবেষণা|বিজ্ঞান"
        + "|పరిశోధన|విజ్ఞానం|సైన్స్|研究|科学|科學|实验|実験"],
    ["history", "history|genealogy|ancestry|heritage"
        + "|historia|historik|släktforskning|släkt|släkten|geschichte|ahnenforschung|genealogie"
        + "|histoire|généalogie|genealogía|história|история|генеалогия|tarih|soyağacı"
        + "|sejarah|silsilah|lich su|gia pha|tarihi|تاريخ|تاریخ|היסטוריה|תולדות"
        + "|इतिहास|ইতিহাস|చరిత్ర|历史|歷史|家谱|歴史|家系"],
    ["shopping", "shopping|purchases|orders|wishlist|wishlists|shop"
        + "|inköp|köp|beställningar|önskelista|handla|einkaufen|einkäufe|bestellungen|wunschliste"
        + "|achats|commandes|compras|pedidos|lista de deseos|покупки|заказы|шопинг"
        + "|alışveriş|siparişler|belanja|pembelian|pesanan|mua sam|don hang|siyayya|sayayya"
        + "|تسوق|مشتريات|طلبات|خریداری|شاپنگ|קניות|הזמנות|खरीदारी|शॉपिंग|खरेदी|কেনাকাটা"
        + "|షాపింగ్|కొనుగోళ్లు|购物|購物|订单|買い物|ショッピング|注文"],
    ["calendar", "calendar|calendars|events|event|meetings|meeting|schedule|appointments|agenda|conferences"
        + "|kalender|kalendern|evenemang|händelser|möten|möte|schema|aktiviteter"
        + "|termine|veranstaltungen|besprechungen|calendrier|événements|réunions|rendez vous"
        + "|calendario|eventos|reuniones|citas|calendário|reuniões"
        + "|календарь|события|встречи|мероприятия|takvim|etkinlikler|toplantılar"
        + "|acara|rapat|pertemuan|jadwal|lich|su kien|cuoc hop|kalanda|taruka|tarurruka"
        + "|تقويم|فعاليات|أحداث|اجتماعات|کیلنڈر|تقریبات|میٹنگز|לוח שנה|אירועים|פגישות"
        + "|कैलेंडर|कार्यक्रम|बैठकें|दिनदर्शिका|बैठका|ক্যালেন্ডার|অনুষ্ঠান|সভা"
        + "|క్యాలెండర్|కార్యక్రమాలు|సమావేశాలు|日历|日曆|日程|活动|会议|會議|カレンダー|予定|イベント|会議"],
    ["presentations", "presentations|presentation|slides|slideshows|decks|talks|keynotes"
        + "|presentationer|bildspel|präsentationen|präsentation|folien|vorträge"
        + "|présentations|diapositives|diaporamas|presentaciones|diapositivas|apresentações"
        + "|презентации|слайды|sunumlar|sunum|slaytlar|presentasi|salindia|thuyet trinh|trinh chieu"
        + "|gabatarwa|عروض|عروض تقديمية|شرائح|پریزنٹیشنز|מצגות"
        + "|प्रस्तुतियाँ|प्रेजेंटेशन|सादरीकरणे|উপস্থাপনা|প্রেজেন্টেশন|ప్రెజెంటేషన్లు"
        + "|演示|幻灯片|簡報|プレゼン|スライド"],
    ["templates", "templates|template|mallar|mall|vorlagen|vorlage|modèles|modèle|plantillas|plantilla"
        + "|modelos|шаблоны|şablonlar|templat|bieu mau|samfuri|قوالب|سانچے|ٹیمپلیٹس|תבניות"
        + "|टेम्पलेट|साँचे|साचे|টেমপ্লেট|టెంప్లేట్లు|模板|テンプレート|ひな形"],
    ["contracts", "contracts|contract|agreements|certificates|certificate|diplomas|legal|deeds"
        + "|avtal|avtalen|kontrakt|certifikat|intyg|betyg|diplom|juridik|juridiskt"
        + "|verträge|vertrag|zertifikate|urkunden|zeugnisse|rechtliches"
        + "|contrats|contrat|certificats|diplômes|juridique|contratos|contrato|certificados|jurídico"
        + "|договоры|контракты|сертификаты|дипломы|sözleşmeler|sertifikalar|diplomalar"
        + "|kontrak|perjanjian|sertifikat|ijazah|hop dong|chung chi|bang cap|kwangila|takardar shaida"
        + "|عقود|شهادات|اتفاقيات|معاہدے|سرٹیفکیٹ|اسناد|חוזים|תעודות|הסכמים"
        + "|अनुबंध|प्रमाणपत्र|समझौते|करार|प्रमाणपत्रे|চুক্তি|সনদ|সার্টিফিকেট|ఒప్పందాలు|సర్టిఫికెట్లు"
        + "|合同|合約|证书|證書|协议|契約|証明書"],
    ["insurance", "insurance|insurances|försäkr*|versicherungen|versicherung|assurances|assurance"
        + "|seguros|seguro|страховка|страхование|sigorta|asuransi|bao hiem|inshora"
        + "|تأمين|انشورنس|بیمہ|ביטוח|ביטוחים|बीमा|विमा|বীমা|బీమా|保险|保險|保険"],
    ["tasks", "tasks|task|todo|todos|to do|checklists|checklist"
        + "|uppgifter|att göra|checklistor|aufgaben|zu erledigen|tâches|a faire|tareas|pendientes"
        + "|tarefas|pendentes|задачи|дела|görevler|yapılacaklar|tugas|nhiem vu|abubuwan yi"
        + "|مهام|ٹاسک|משימות|कार्य सूची|टास्क|कामे|কাজের তালিকা|పనులు|任务|任務|待办|待辦|タスク|やること"],
    ["maps", "maps|map|gps|routes|kartor|karta|karten|karte|cartes|mapas|mapa|карты"
        + "|haritalar|harita|peta|ban do|taswira|taswirori|خرائط|خريطة|نقشے|نقشہ|מפות"
        + "|नक्शे|मानचित्र|नकाशे|মানচিত্র|మ్యాప్స్|పటాలు|地图|地圖|地図|マップ"],
    ["cars", "cars|car|vehicles|vehicle|auto|autos|bilar|bil|bilen|fordon|fahrzeuge|wagen"
        + "|voitures|voiture|coches|coche|carros|carro|машины|автомобили|авто"
        + "|arabalar|araba|araçlar|mobil|xe|o to|motoci|mota|سيارات|سيارة|گاڑیاں|گاڑی"
        + "|רכבים|מכוניות|רכב|गाड़ियाँ|कार|गाड्या|গাড়ি|కార్లు|వాహనాలు|汽车|汽車|车辆|自動車|クルマ"],
    ["boats", "boats|boat|sailing|ships|yacht|båtar|båt|båten|segling|boote|boot|segeln|schiffe"
        + "|bateaux|bateau|voile|barcos|barco|лодки|яхты|корабли|tekneler|tekne|yelken"
        + "|kapal|perahu|thuyen|jirgin ruwa|قوارب|سفن|کشتیاں|סירות|שיט|नावें|नाव|होड्या|নৌকা|పడవలు"
        + "|船只|船隻|帆船|船舶|ボート"],
    ["tools", "tools|tool|utilities|settings|config|configuration|setup|drivers"
        + "|verktyg|inställningar|konfiguration|drivrutiner|werkzeuge|einstellungen|treiber"
        + "|outils|paramètres|réglages|herramientas|ajustes|configuración|ferramentas|configurações|definições"
        + "|инструменты|настройки|утилиты|ayarlar|alat|peralatan|pengaturan|cong cu|cai dat"
        + "|kayan aiki|saituna|أدوات|إعدادات|اوزار|ٹولز|ترتیبات|כלים|הגדרות"
        + "|उपकरण|टूल्स|सेटिंग्स|साधने|सेटिंग्ज|সরঞ্জাম|সেটিংস|సాధనాలు|సెట్టింగ్‌లు"
        + "|工具|设置|設定|ツール|ユーティリティ"],
    ["temporary", "temporary|temp|tmp|scratch|tillfälligt|tillfälliga|temporär|temporaire|temporal"
        + "|temporário|временное|временные|geçici|sementara|tam thoi|wucin gadi"
        + "|مؤقت|عارضی|זמני|זמניים|अस्थायी|तात्पुरते|অস্থায়ী|తాత్కాలిక|临时|臨時|一時|テンポラリ"],
    ["private", "private|secret|secrets|passwords|password|keys|vault|confidential"
        + "|privat|privata|hemligt|hemlig|lösenord|nycklar|geheim|passwörter|kennwörter"
        + "|privé|confidentiel|mots de passe|privado|secreto|contraseñas|senhas"
        + "|приватное|секретно|пароли|özel|gizli|şifreler|parolalar|rahasia|kata sandi"
        + "|rieng tu|mat khau|bi mat|sirri|kalmar sirri"
        + "|خاص|سري|كلمات المرور|نجی|خفیہ|پاس ورڈ|פרטי|סודי|סיסמאות"
        + "|निजी|गोपनीय|पासवर्ड|खाजगी|গোপন|পাসওয়ার্ড|ప్రైవేట్|రహస్యం|పాస్‌వర్డ్‌లు"
        + "|私人|私密|密码|密碼|プライベート|秘密|パスワード"],
    ["christmas", "christmas|xmas*|jul|julen|julafton|julb*|julk*|julm*|julf*|julg*|julp*"
        + "|weihnacht*|noël|navidad|natal|рождество|noel|yılbaşı|giang sinh|kirsimeti"
        + "|عيد الميلاد|کرسمس|חג המולד|क्रिसमस|नाताळ|বড়দিন|ক্রিসমাস|క్రిస్మస్|圣诞|聖誕|クリスマス"],
    ["wedding", "wedding|weddings|marriage|bröllop|bröllopet|hochzeit|mariage|boda|bodas|casamento"
        + "|свадьба|düğün|nikah|pernikahan|dam cuoi|aure|زفاف|عرس|شادی|חתונה"
        + "|शादी|विवाह|लग्न|বিয়ে|పెళ్లి|వివాహం|婚礼|婚禮|結婚式|ウェディング"],
    ["birthday", "birthday|birthdays|party|parties|bday"
        + "|födelsedag|födelsedagar|kalas|fest|fester|geburtstag|feier|feiern|anniversaire|fête"
        + "|cumpleaños|cumple|fiesta|aniversário|festa|день рождения|праздник|doğum günü|parti"
        + "|ulang tahun|pesta|sinh nhat|tiec|ranar haihuwa|biki"
        + "|عيد ميلاد|حفلة|سالگرہ|יום הולדת|מסיבה|जन्मदिन|पार्टी|वाढदिवस|জন্মদিন|పుట్టినరోజు"
        + "|生日|派对|誕生日|パーティー"],
    ["easter", "easter|påsk*|ostern|pâques|pascua|semana santa|páscoa|пасха|paskalya|paskah"
        + "|phuc sinh|ista|عيد الفصح|الفصح|ایسٹر|פסחא|ईस्टर|ইস্টার|ఈస్టర్|复活节|復活節|イースター|復活祭"],
    ["favorites", "favorit*|favourit*|favs|best|starred|bästa|favoris|избранное"
        + "|favoriler|sık kullanılanlar|yeu thich|zababbu|مفضلة|پسندیدہ|מועדפים"
        + "|पसंदीदा|आवडते|প্রিয়|ఇష్టమైనవి|收藏|最爱|お気に入り"],
    ["chat", "chat|chats|messages|conversations|whatsapp|dialogs|dialogues|sms|telegram"
        + "|chatt|chattar|meddelanden|samtal|konversationer|nachrichten|unterhaltungen|discussions"
        + "|mensajes|conversaciones|mensagens|conversas|чаты|сообщения|переписка"
        + "|sohbetler|mesajlar|pesan|obrolan|tin nhan|tro chuyen|sakonni|hira"
        + "|رسائل|محادثات|دردشة|پیغامات|گفتگو|چیٹ|הודעות|שיחות"
        + "|संदेश|चैट|बातचीत|गप्पा|বার্তা|চ্যাট|సందేశాలు|చాట్|聊天|消息|对话|チャット|メッセージ|会話"],
    ["public", "public|shared|sharing|share|publikt|offentligt|delat|delade|gemensamt"
        + "|öffentlich|geteilt|freigaben|partagé|partages|público|compartido|compartidos"
        + "|compartilhado|partilhado|общие|общее|публичные|herkese açık|paylaşılan|ortak"
        + "|publik|umum|bersama|cong khai|chia se|عام|مشترك|مشتركة|عوامی|مشترکہ|ציבורי|משותף"
        + "|सार्वजनिक|साझा|सामायिक|সর্বজনীন|শেয়ার করা|పబ్లిక్|భాగస్వామ్యం|公共|共享|公开|公開|共有"]
]

// Small letters without accents, as the names are compared. The dotless ı of Turkish
// is an i here, since a capital I gives one or the other.
function plain(text) {
    return text.normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase().replace(/ı/g, "i")
}

const between = /[\s_\-.,;:!?()\[\]{}'"’‘&+\/\\|#@~*=<>،؛。、・「」–—]+/

function wordsOf(text) {
    return text.split(between).filter(word => word !== "")
}

const eastern = /[\u3040-\u30ff\u3400-\u9fff\uf900-\ufaff]/

// By the first word of each entry, the entries with the most words first; the
// starts of words, the longest first; and the Chinese and Japanese words.
const whole = new Map()
const starts = []
const anywhere = []

for (const [emblem, words] of lists) {
    for (const entry of words.split("|")) {
        if (eastern.test(entry)) {
            // As the name is: kana such as ダ come apart in plain().
            anywhere.push({ word: plain(entry), emblem: emblem })
        } else if (entry.endsWith("*")) {
            starts.push({ start: plain(entry.slice(0, -1)), emblem: emblem })
        } else {
            const parts = wordsOf(plain(entry))
            const known = whole.get(parts[0]) ?? []
            if (!known.some(other => other.parts.join(" ") === parts.join(" ")))
                known.push({ parts: parts, emblem: emblem })
            whole.set(parts[0], known)
        }
    }
}
for (const known of whole.values())
    known.sort((a, b) => b.parts.length - a.parts.length)
starts.sort((a, b) => b.start.length - a.start.length)

// A word as it is written and, in Arabic and Hebrew, without "the" in front.
function formsOf(word) {
    if (word.length > 3 && word.startsWith("ال"))
        return [word, word.substring(2)]
    if (word.length > 3 && word.startsWith("ה"))
        return [word, word.substring(1)]
    return [word]
}

// The name of the picture for a folder, or an empty string.
function emblemOf(name) {
    const text = plain(name)
    const words = wordsOf(text)
    for (let at = 0; at < words.length; ++at) {
        for (const word of formsOf(words[at])) {
            for (const entry of whole.get(word) ?? []) {
                if (entry.parts.every((part, step) => step === 0 || words[at + step] === part))
                    return entry.emblem
            }
            const start = starts.find(one => word.startsWith(one.start))
            if (start)
                return start.emblem
        }
    }
    let found = ""
    let first = text.length
    if (!eastern.test(text))
        return found
    for (const one of anywhere) {
        const place = text.indexOf(one.word)
        if (place >= 0 && place < first) {
            first = place
            found = one.emblem
        }
    }
    return found
}

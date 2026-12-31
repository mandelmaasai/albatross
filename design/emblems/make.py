# Makes the pictures on Diggy's folders (shell/images/emblems/*.svg): line drawings on
# a grid of 24, in the dark brown of the folder's front, chosen by a word in the folder's
# name (shell/folderwords.js). Run from the top of the repository:
#
#     python3 design/emblems/make.py shell/images/emblems
import os, sys
out = sys.argv[1]
C = "#8f673f"
S = f'fill="none" stroke="{C}" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"'
F = f'fill="{C}"'
def p(d): return f'<path {S} d="{d}"/>'
def c(x, y, r, fill=False): return f'<circle {F if fill else S} cx="{x}" cy="{y}" r="{r}"/>'
def r(x, y, w, h, rx=0, extra=""): return f'<rect {S}{extra} x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}"/>'
def fp(d): return f'<path {F} d="{d}"/>'
E = {
 "documents": p("M6 3h8l4 4v14H6zM14 3v4h4M9 12h6M9 16h6"),
 "pictures": r(3,5,18,14,2) + p("M4.5 17.5 9 12l4 4.5 2.5-2.5 4 3.5") + c(16,9.5,1.6,True),
 "videos": c(12,12,9) + fp("M10 8.5v7l6-3.5z"),
 "music": p("M9 18V6l10-2v12") + c(7,18,2,True) + c(17,16,2,True),
 "downloads": p("M12 3v11M7.5 9.5 12 14l4.5-4.5M4 15v4a1 1 0 0 0 1 1h14a1 1 0 0 0 1-1v-4"),
 "screen": r(3,4,18,12,1.5) + p("M9 20h6M12 16v4"),
 "projects": p("M12 3 21 8l-9 5-9-5zM3 12l9 5 9-5M3 16l9 5 9-5"),
 "work": r(3,7,18,13,2) + p("M9 7V5a1 1 0 0 1 1-1h4a1 1 0 0 1 1 1v2M3 12.5h18"),
 "personal": c(12,8,4) + p("M4 21a8 8 0 0 1 16 0"),
 "friends": c(9,8,3.2) + p("M3 20a6 6 0 0 1 12 0") + c(16.5,9,2.6) + p("M15.5 14.1a5 5 0 0 1 6 4.9"),
 "family": p("M12 20C5 14.5 3 11.5 3 8.5a4.5 4.5 0 0 1 9-1.5 4.5 4.5 0 0 1 9 1.5c0 3-2 6-9 11.5z"),
 "travel": p("M12 2.5c1 0 1.6 1 1.6 2.4V9l7.4 4.5V16l-7.4-2.3V18l2.4 1.8v1.7L12 20.6l-4 .9v-1.7l2.4-1.8v-4.3L3 16v-2.5L10.4 9V4.9c0-1.4.6-2.4 1.6-2.4z"),
 "finance": f'<ellipse {S} cx="12" cy="6" rx="7" ry="2.5"/>' + p("M5 6v4c0 1.4 3.1 2.5 7 2.5s7-1.1 7-2.5V6M5 10v4c0 1.4 3.1 2.5 7 2.5s7-1.1 7-2.5v-4M5 14v4c0 1.4 3.1 2.5 7 2.5s7-1.1 7-2.5v-4"),
 "school": p("M2 9.5 12 5l10 4.5-10 4.5zM6 11.5V16c0 1.5 2.7 3 6 3s6-1.5 6-3v-4.5M22 9.5v5"),
 "books": p("M3.5 4h7A1.5 1.5 0 0 1 12 5.5V20a1.5 1.5 0 0 0-1.5-1.5h-7zM20.5 4h-7A1.5 1.5 0 0 0 12 5.5V20a1.5 1.5 0 0 1 1.5-1.5h7z"),
 "writing": p("M4 20l1-4.5L15.5 5a2.1 2.1 0 0 1 3 3L8 18.5zM13.5 7l3 3M12 20h8"),
 "design": p("M12 3a9 9 0 0 0 0 18c1.4 0 2-1 2-2s-.8-1.5-.8-2.5S14 15 15 15h2.5a3.5 3.5 0 0 0 3.5-3.5C21 6.8 17 3 12 3z") + c(7.5,11,1.2,True) + c(9.5,7,1.2,True) + c(14.5,7,1.2,True) + c(17,10.5,1.2,True),
 "fonts": p("M3 19 8 5l5 14M5 14.5h6M20.5 12v7") + c(17.5,15.5,3),
 "code": p("M8 7l-5 5 5 5M16 7l5 5-5 5M13.5 5l-3 14"),
 "games": r(2.5,7,19,11,5) + p("M8 10v5M5.5 12.5h5") + c(15.5,11,1.2,True) + c(18,14,1.2,True),
 "archive": r(3,4,18,5,1) + p("M5 9v10a1 1 0 0 0 1 1h12a1 1 0 0 0 1-1V9M10 13h4"),
 "home": p("M3 11.5 12 3.5l9 8M5 10v10h14V10M10 20v-5h4v5"),
 "nature": p("M5 19C5 10 10 5 20 4c-1 10-6 15-15 15zM5 19l8-8"),
 "food": p("M6 3v5a3 3 0 0 0 6 0V3M9 3v18M18 21V3c-2 1.5-3.5 4-3.5 7v3H18"),
 "health": p("M2 12h4l2.5-6 4 12 2.5-6H22"),
 "sports": c(12,12,9) + p("M5.6 5.6c3.3 3.3 3.3 9.5 0 12.8M18.4 5.6c-3.3 3.3-3.3 9.5 0 12.8"),
 "animals": f'<ellipse {F} cx="12" cy="16" rx="4.5" ry="3.8"/>' + c(5.8,10.5,1.9,True) + c(9.4,6.3,2,True) + c(14.6,6.3,2,True) + c(18.2,10.5,1.9,True),
 "science": p("M8.5 3h7M10 3v6l-5.5 9.5A1.7 1.7 0 0 0 6 21h12a1.7 1.7 0 0 0 1.5-2.5L14 9V3M7 15h10"),
 "history": p("M3 9l9-5 9 5zM6 11.5v6M10 11.5v6M14 11.5v6M18 11.5v6M3 20.5h18"),
 "shopping": p("M5 8h14l-1 13H6zM9 10.5V6.5a3 3 0 0 1 6 0v4"),
 "calendar": r(3,5,18,16,2) + p("M3 10h18M8 3v4M16 3v4") + c(8,14.5,1.1,True) + c(12,14.5,1.1,True) + c(16,14.5,1.1,True),
 "presentations": r(3,4,18,12,1) + p("M8 13v-2.5M12 13V8M16 13V9.5M12 16v3M8.5 21l3.5-2 3.5 2"),
 "templates": r(5.5,3,13,18,1.5,' stroke-dasharray="2.4 2.2"') + p("M9 8h6M9 12h6M9 16h3"),
 "contracts": p("M12 21H5V3h9l4 4v4M14 3v4h4M8 8h4M8 12h5") + c(17,15.5,3) + p("M15.3 18 15 21.5l2-1 2 1-.3-3.5"),
 "insurance": p("M12 3 4 6v6c0 4.5 3.4 8 8 9 4.6-1 8-4.5 8-9V6z"),
 "tasks": r(3,3,18,18,3) + p("M7.5 12l3 3 6-6.5"),
 "maps": p("M3 6l6-2 6 2 6-2v14l-6 2-6-2-6 2zM9 4v14M15 6v14"),
 "cars": p("M5 13l1.6-4.6A2 2 0 0 1 8.5 7h7a2 2 0 0 1 1.9 1.4L19 13M6 18v2M18 18v2") + r(3,13,18,5,1.5) + c(7,15.5,1,True) + c(17,15.5,1,True),
 "boats": p("M3 16h18l-3 4H6zM12 3v13M12 4.5 18.5 14H12M10 7.5 5.5 14H10"),
 "tools": p("M15 3.5a5 5 0 0 0-4.6 6.9L3.8 17a2.2 2.2 0 0 0 3.1 3.1l6.6-6.6A5 5 0 0 0 20.4 9l-3.1 3-2.8-.7-.7-2.8 3-3.1A5 5 0 0 0 15 3.5z"),
 "temporary": p("M6 3h12M6 21h12M7.5 3v2c0 3 4.5 5 4.5 7s-4.5 4-4.5 7v2M16.5 3v2c0 3-4.5 5-4.5 7s4.5 4 4.5 7v2") + fp("M9.3 19.6h5.4L12 16.8z"),
 "private": r(4.5,10.5,15,10.5,2) + p("M8 10.5V7a4 4 0 0 1 8 0v3.5") + c(12,15.7,1.4,True),
 "christmas": p("M12 2 7 8h3l-4.5 5.5H9L4 19h16l-5-5.5h3.5L14 8h3zM12 19v3"),
 "wedding": c(8.5,14.5,5) + c(15.5,14.5,5) + p("M7 6.5 8.5 4h0l1.5 2.5-1.5 2z"),
 "birthday": p("M3.5 21h17M5 21v-7a1 1 0 0 1 1-1h12a1 1 0 0 1 1 1v7M5 16.5c1.2 1.2 2.3 1.2 3.5 0s2.3-1.2 3.5 0 2.3 1.2 3.5 0 2.3-1.2 3.5 0M8 13v-3M12 13v-3M16 13v-3") + c(8,7,1.1,True) + c(12,7,1.1,True) + c(16,7,1.1,True),
 "easter": p("M12 3c-3.9 0-7 6-7 10.5a7 7 0 0 0 14 0C19 9 15.9 3 12 3zM5.4 12.3 7.6 10.8l2.2 1.5 2.2-1.5 2.2 1.5 2.2-1.5 2.2 1.5") + c(9,16,1,True) + c(12,17,1,True) + c(15,16,1,True),
 "favorites": f'<polygon {S} points="12,2.5 14.8,8.9 21.5,9.5 16.4,14 18,20.8 12,17.2 6,20.8 7.6,14 2.5,9.5 9.2,8.9"/>',
 "chat": p("M4 4h16a2 2 0 0 1 2 2v9a2 2 0 0 1-2 2h-9l-5 4v-4H4a2 2 0 0 1-2-2V6a2 2 0 0 1 2-2z"),
 "public": c(12,12,9) + f'<ellipse {S} cx="12" cy="12" rx="3.8" ry="9"/>' + p("M3 12h18"),
}
os.makedirs(out, exist_ok=True)
for name, body in E.items():
    with open(os.path.join(out, name + ".svg"), "w") as f:
        f.write(f'<svg xmlns="http://www.w3.org/2000/svg" width="48" height="48" viewBox="0 0 24 24">{body}</svg>\n')
print(len(E), "emblems,", sum(os.path.getsize(os.path.join(out, n + ".svg")) for n in E), "bytes")
print(" ".join(E))

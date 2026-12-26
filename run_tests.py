"""Chay 27 ca kiem thu tren schema RIENG university_btl_nhom09_test (bi xoa va tao lai).
Dung (Linux/WSL, tu thu muc goc cua bai): make && python3 /duong/dan/run_tests.py
Bien moi truong: MYSQL_ARGS (vd "-uroot -pMATKHAU -h127.0.0.1"), APP_CNF (file db.cnf tro toi schema _test)."""
import os, csv, re, shlex, subprocess, tempfile, time
DB = "university_btl_nhom09_test"
EXE = os.environ.get("APP", "/tmp/btl-nhom09/btl_nhom9")
SV = {1:("202513060","Q01","task1_unassigned_sections"), 2:("202513060","Q02","task2_assign_instructor"),
      3:("202513043","Q03","task3_instructor_schedule"), 4:("202513043","Q04","task4_update_or_delete_assignment"),
      5:("202513064","Q05","task5_teaching_load_stats"), 6:("202513064","Q06","task6_update_quota"),
      7:("202513074","Q07","task7_suggest_instructors"), 8:("202513074","Q08","task8_department_stats")}
ARGS = shlex.split(os.environ.get("MYSQL_ARGS", "-uroot"))
def sql(q, db=DB):
    return subprocess.run(["mysql", *ARGS, "-N", "-B", *([db] if db else [])], input=q, text=True, capture_output=True, check=True).stdout.strip()
def num(q): return int(sql(q))
sql(f"DROP DATABASE IF EXISTS {DB}", None)
for i, f in enumerate(sorted(os.listdir("sql"))[:5]):
    t = open("sql/" + f, encoding="utf-8").read().replace("university_btl_nhom09", DB)
    sql(t, DB if i else None)
cnf = os.environ.get("APP_CNF")
if not cnf:
    cnf = tempfile.mktemp()
    open(cnf, "w").write(f"[client]\nuser=root\ndatabase={DB}\n")
assert re.search(rf"^database={DB}$", open(cnf).read(), re.M), "APP_CNF phai tro toi schema _test"
def app(*lines, config=None):
    r = subprocess.run([EXE, config or cnf], input="\n".join(lines) + "\n\n0\n\n", text=True, capture_output=True, timeout=60)
    body = r.stdout
    a = body.find("\n=== MENU")
    if a >= 0: body = body[a:body.find("Nhan Enter", a)]
    return body.strip()
rows = []
def case(tid, tv, menu, kind, inp, expect, out, ok, actual):
    st = "PASS" if ok else "FAIL"
    open(f"evidence/team/{tid}.txt", "w", encoding="utf-8").write(
        f"{tid} - Menu {menu} - {inp}\nMong doi: {expect}\nKiem tra SQL/ket qua: {actual}\nTrang thai: {st}\n\n--- Output chuong trinh ---\n{out}\n")
    sid, qid, fn = SV.get(menu, ("-","-","main"))
    rows.append([tid, sid, qid, fn, kind, inp, expect, actual, st, f"evidence/team/{tid}.txt"])
Y = ("Fall", "2006")
def teaches(i, c="867"): return num(f"SELECT COUNT(*) FROM teaches WHERE ID='{i}' AND course_id='{c}' AND sec_id='1' AND semester='Fall' AND year=2006")
def logs(a=None): return num("SELECT COUNT(*) FROM teaching_assignment_log" + (f" WHERE action_type='{a}'" if a else ""))
free = sql("SELECT ID FROM instructor WHERE ID NOT IN (SELECT ID FROM teaches WHERE semester='Fall' AND year=2006) ORDER BY ID LIMIT 2").split()
X, Z = free

c = sql("SELECT CONCAT_WS('/',(SELECT COUNT(*) FROM instructor),(SELECT COUNT(*) FROM course),(SELECT COUNT(*) FROM section),(SELECT COUNT(*) FROM teaches),(SELECT COUNT(*) FROM teaching_quota))")
b = sql("SELECT CONCAT_WS('/',(SELECT COUNT(*) FROM student),(SELECT COUNT(*) FROM course),(SELECT COUNT(*) FROM takes),(SELECT name FROM student WHERE ID='123'),(SELECT COUNT(*) FROM takes WHERE ID='123'))")
case("T01","Ca nhom","-","baseline","Import SQL 01-05 tren schema moi, sinh vien 123","50/200/100/100/50 va 2000/200/30000/Wingb/13",c+"; "+b,c=="50/200/100/100/50" and b=="2000/200/30000/Wingb/13",c+"; "+b)
o = app("1", *Y, ""); case("T02","TV1",1,"normal","Fall 2006, du lieu goc","Khong co lop trong",o,"Khong co lop hoc phan nao" in o,"0 lop" if "Khong co lop" in o else "Sai")
o = app("4","2","22591","867","1",*Y,"Y"); ok = teaches("22591")==0 and logs("REMOVE")==1
case("T03","TV2",4,"write","Huy phan cong GV 22591, lop 867-1","Xoa 1 dong teaches, them log REMOVE",o,ok,f"teaches={teaches('22591')}, log REMOVE={logs('REMOVE')}")
o = app("1", *Y, ""); case("T04","TV1",1,"normal","Fall 2006 sau khi huy 867-1","Liet ke dung 1 lop (867)",o,"Tong cong: 1 lop" in o and "867" in o,", ".join(f"{c}-{x}" for c,x in re.findall(r"^(\d+)\s+(\d+)\s", o, re.M)) or "khong co lop")
o = app("7","867","1",*Y,"10")
ids = re.findall(r"^(\d+)\s", o, re.M)
bad = [i for i in ids if num(f"SELECT COUNT(*) FROM teaches t JOIN section s USING(course_id,sec_id,semester,year) WHERE t.ID='{i}' AND semester='Fall' AND year=2006 AND time_slot_id='E'")]
case("T05","TV4",7,"search","Goi y cho 867-1, Fall 2006, toi da 10","Toi da 10 GV, khong ai trung slot E",o,0<len(ids)<=10 and not bad,f"{len(ids)} goi y, {len(bad)} trung slot")
o = app("2","74420","867","1",*Y,"N"); ok = "CANH BAO" in o and teaches("74420")==0
case("T06","TV1",2,"quota","GV 74420 da co 3 lop, chon N","Canh bao vuot dinh muc, khong ghi",o,ok,f"teaches={teaches('74420')}")
o = app("2",X,"867","1",*Y); ok = teaches(X)==1 and logs("ASSIGN")==1
case("T07","TV1",2,"commit",f"Phan cong GV {X} vao 867-1","Them teaches va log ASSIGN",o,ok,f"teaches={teaches(X)}, log ASSIGN={logs('ASSIGN')}")
n=logs(); o = app("2",X,"867","1",*Y); case("T08","TV1",2,"invalid","Phan cong trung lap","Tu choi, khong them log",o,"da duoc phan cong" in o and logs()==n,f"tu choi, log={logs()}")
o = app("2","95709","959","1",*Y); ok = "TU CHOI" in o and teaches("95709","959")==0
case("T09","TV1",2,"conflict","GV 95709 (slot M) vao 959-1 (slot M)","Tu choi do trung khung gio",o,ok,f"teaches={teaches('95709','959')}")
o = app("3","74420","Fall","2006"); found = set(re.findall(r"^74420\s.*?2006\s+(\d+)", o, re.M))
case("T10","TV2",3,"search","GV 74420, Fall 2006","Du 3 mon 239, 376, 959",o,found=={"239","376","959"},"mon: "+", ".join(sorted(found)))
o = app("4","1",X,"867","1",*Y,Z,"Y"); ok = teaches(X)==0 and teaches(Z)==1 and logs("REPLACE")==1
case("T11","TV2",4,"commit",f"Doi GV {X} sang {Z}","teaches doi GV, co log REPLACE",o,ok,f"cu={teaches(X)}, moi={teaches(Z)}, log REPLACE={logs('REPLACE')}")
sql("CREATE TRIGGER t_fail BEFORE INSERT ON teaching_assignment_log FOR EACH ROW SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='TEST: loi ghi log'")
n=logs(); o = app("4","2",Z,"867","1",*Y,"Y"); ok = "rollback" in o and teaches(Z)==1 and logs()==n
sql("DROP TRIGGER t_fail")
case("T12","TV2",4,"rollback","Trigger ep loi INSERT log khi huy","ROLLBACK: phan cong con nguyen",o,ok,f"teaches={teaches(Z)}, log={logs()}")
o = app("6","74420","1","4","test qua tai"); q = sql("SELECT CONCAT(max_sections,'/',max_credits) FROM teaching_quota WHERE ID='74420'")
case("T13","TV3",6,"write","Dinh muc GV 74420 = 1 lop / 4 TC","Luu 1/4",o,q=="1/4","dinh muc="+q)
o = app("5",*Y,"","1"); case("T14","TV3",5,"report","Fall 2006, chi GV qua tai","Co GV 74420, trang thai Qua tai",o,bool(re.search(r"^74420 .*Qua tai",o,re.M))," ".join((re.findall(r"^74420 .*$",o,re.M) or ["khong thay 74420"])[0].split()))
def dept_check(out):
    want = {r.split("\t")[0]: tuple(int(v) for v in r.split("\t")[1:]) for r in sql(
        "SELECT c.dept_name, COUNT(*), SUM(s.x), COUNT(*)-SUM(s.x), SUM(s.x*c.credits) FROM "
        "(SELECT course_id, (course_id,sec_id,semester,year) IN (SELECT course_id,sec_id,semester,year FROM teaches) AS x "
        "FROM section WHERE semester='Fall' AND year=2006) s JOIN course c USING(course_id) GROUP BY c.dept_name").splitlines()}
    got = {m[0].strip(): tuple(int(v) for v in m[2:]) for m in re.findall(r"^(.{18}) +(\d+) +(\d+) +(\d+) +(\d+) +(\d+) ", out, re.M)}
    return [d for d in want if got.get(d) != want[d]]
saved = sql("SELECT ID FROM teaches WHERE course_id='959' AND sec_id='1' AND semester='Fall' AND year=2006").split()
sql("DELETE FROM teaches WHERE course_id='959' AND sec_id='1' AND semester='Fall' AND year=2006")
o = app("8",*Y); diff = dept_check(o)
for i in saved: sql(f"INSERT INTO teaches VALUES('{i}','959','1','Fall',2006)")
case("T15","TV4",8,"report","Thong ke khoa, Fall 2006, co 1 lop trong","Moi khoa khop SQL",o,not diff and "toan truong: 1." in o,f"{len(diff)} khoa lech")
o = app(config="khong_ton_tai.cnf"); case("T16","Ca nhom","-","error","File cau hinh khong ton tai","Bao loi, thoat an toan",o,"Khong tim thay file cau hinh" in o,"Bao loi va thoat")
n = logs(); o = app("4","1",Z,"867","1",*Y,"74420","N")
ok = "CANH BAO" in o and teaches(Z)==1 and teaches("74420")==0 and logs()==n
case("T17","TV2",4,"quota",f"Doi {Z} sang 74420 dang vuot dinh muc, chon N","Canh bao, khong doi",o,ok,f"cu={teaches(Z)}, moi={teaches('74420')}")

o = app("2","36897","304","1","Fall","2009","Y"); got = num("SELECT COUNT(*) FROM teaches WHERE ID='36897' AND course_id='304'")
o7 = app("7","304","1","Fall","2009","50")
case("T18","TV1",2,"conflict","GV 36897 (slot C) vao 304-1 (slot H, chong gio)","Menu 2 tu choi, Menu 7 khong goi y",o+"\n\n"+o7,
     "TU CHOI" in o and got==0 and not re.search(r"^36897\s",o7,re.M),f"teaches={got}")

try:
    # bo output (DEVNULL) de neu chuong trinh lap vo han thi script khong bi day bo nho
    r = subprocess.run([EXE,cnf], input="", text=True, stdout=subprocess.DEVNULL, timeout=5); ok = r.returncode==0; act = f"thoat ma {r.returncode}"
except subprocess.TimeoutExpired:
    ok, act = False, "treo"
o = act
case("T19","Ca nhom","-","error","Het du lieu nhap (EOF)","Thoat, khong lap vo han",o,ok,act)

exe = os.path.abspath(EXE)
with tempfile.TemporaryDirectory() as d:
    open(os.path.join(d,"db.cnf"),"w").write(open(cnf).read())
    r = subprocess.run([exe], cwd=d, input="0\n", text=True, capture_output=True, timeout=20)
ok = "Da ket noi thanh cong" in r.stdout
case("T20","Ca nhom","-","normal","Chay khong tham so, db.cnf o thu muc hien tai","Ket noi duoc",r.stdout,ok,"ket noi duoc" if ok else "khong ket noi")

o = app("3","74420",*Y); days = re.findall(r"^74420\s.*?\s239\s.*?\s([MTWRF])\s+\d\d:", o, re.M)
case("T21","TV2",3,"report","Lich GV 74420, Fall 2006","Thu M,W,F; slot chua co gio duoc ghi ro",o,days==["M","W","F"] and "chua co gio" in o,"thu: "+",".join(days))

W = sql("SELECT ID FROM instructor WHERE ID NOT IN (SELECT ID FROM teaches) ORDER BY ID LIMIT 1")
o = app("2",W,"105","1","fall","2009","Y"); sem = sql(f"SELECT semester FROM teaches WHERE ID='{W}' AND course_id='105'")
case("T22","TV1",2,"normal","Nhap hoc ky 'fall' (chu thuong)","Luu thanh 'Fall'",o,sem=="Fall","luu: "+(sem or "khong co"))

V = sql("SELECT ID FROM instructor WHERE ID NOT IN (SELECT ID FROM teaches WHERE semester='Fall' AND year=2006) ORDER BY ID LIMIT 1")
app("2",V,"239","1",*Y,"Y"); o = app("8",*Y); diff = dept_check(o); two = num("SELECT COUNT(*) FROM teaches WHERE course_id='239' AND sec_id='1' AND semester='Fall' AND year=2006")
case("T23","TV4",8,"report","Lop 239-1 co 2 giang vien","Tin chi chi tinh 1 lan",o,two==2 and not diff,f"{two} GV, {len(diff)} khoa lech")

n = logs(); o = app("4","1",V,"239","1",*Y,"74420")
case("T24","TV2",4,"invalid","Doi sang nguoi dang dong day chinh lop do","Bao da duoc phan cong",o,"da duoc phan cong" in o and logs()==n,"bao da duoc phan cong" if "da duoc phan cong" in o else "thong bao khac")

o = app("8","Abc","2006"); o1 = app("1",*Y,"Khongco")
case("T25","TV1",1,"invalid","Hoc ky 'Abc'; khoa 'Khongco'","Bao loi ro rang",o+"\n\n"+o1,"Hoc ky khong hop le" in o and "Khong tim thay khoa" in o1,"bao loi ca hai")

# Phien khac giao lop 304-1 cho GV U trong khi app dang giao 242-1 (trung gio) cho cung GV
U = sql("SELECT ID FROM instructor WHERE ID NOT IN (SELECT ID FROM teaches WHERE semester='Fall' AND year=2009) ORDER BY ID LIMIT 1")
other = subprocess.Popen(["mysql",*ARGS,DB,"-e",f"BEGIN; SELECT ID FROM instructor WHERE ID='{U}' FOR UPDATE; "
    f"INSERT INTO teaches VALUES('{U}','304','1','Fall',2009); SELECT SLEEP(3); COMMIT;"], stdout=subprocess.DEVNULL)
time.sleep(1)
o = app("2",U,"242","1","Fall","2009","Y"); other.wait()
got = num(f"SELECT COUNT(*) FROM teaches WHERE ID='{U}' AND course_id='242'")
case("T26","TV1",2,"concurrency","Hai phien cung phan cong 1 GV vao 2 lop chong gio","Phien sau bi tu choi",o,"Du lieu vua thay doi" in o and got==0,f"teaches 242={got}")

sql(f"DROP DATABASE {DB}", None)
for i, f in enumerate(sorted(os.listdir("sql"))[:5]):
    t = open("sql/" + f, encoding="utf-8").read().replace("university_btl_nhom09", DB)
    r = subprocess.run(["mysql",*ARGS,*([DB] if i else [])], input=t, text=True, capture_output=True)
    if r.returncode: break
act = r.stderr.strip() if r.returncode else f"khong loi, log={logs()}"
case("T27","Ca nhom","-","baseline","DROP schema thu roi import lai SQL 01-05","Khong loi, du lieu ve ban dau",act,r.returncode==0 and logs()==0,act)

with open("test_matrix.csv","w",newline="",encoding="utf-8-sig") as f:
    w=csv.writer(f); w.writerow("test_id,student_id,query_id,function_name,test_type,input_or_precondition,expected_result,actual_result,status,evidence_file".split(",")); w.writerows(rows)
print("\n".join(f"{r[0]} {r[8]} {r[7]}" for r in rows))

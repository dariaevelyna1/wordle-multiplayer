import time
import queue
import tkinter as tk

root = tk.Tk()
log = tk.Text(root)
log.pack()

q = queue.Queue()
for i in range(100):
    q.put("PROGRESS bob 3 GYXXG")

t_get = 0
t_insert = 0
t_see = 0

for i in range(100):
    a = time.perf_counter()
    line = q.get()
    b = time.perf_counter()
    log.insert(tk.END, line + "\n")
    c = time.perf_counter()
    log.see(tk.END)
    d = time.perf_counter()

    t_get = t_get + (b - a)
    t_insert = t_insert + (c - b)
    t_see = t_see + (d - c)

root.update()      # lets Tkinter finish its delayed work

print("get:    ", round(t_get / 100 * 1000, 4), "ms per line")
print("insert: ", round(t_insert / 100 * 1000, 4), "ms per line")
print("see:    ", round(t_see / 100 * 1000, 4), "ms per line")
root.destroy()

import random
import string

# Number of contacts to generate
NUM_CONTACTS = 50

# Some Bangladeshi-style names (you can modify this list)
first_names = [
    "Fatema", "Sadia", "Tahmina", "Sanzida", "Ayesha", "Mst.", "Jerin", "Sumaiya",
    "Nazia", "Ashika", "Roudala", "Moriam", "Khadiza", "Israt", "Faria", "Aishwarya",
    "Sakina", "Mastura", "Ashamony", "Bibi", "Sumaia", "Katha", "Antu", "Hala"
]

last_names = [
    "Jahan", "Binta", "Akter", "Rahman", "Haque", "Sultana", "Roy", "Alam",
    "Begum", "Khatun", "Khan", "Ahmed", "Islam", "Hossain", "Chowdhury", "Mia"
]

# Bangladeshi phone prefixes
phone_prefixes = ["013", "014", "015", "016", "017", "018", "019"]

def random_name():
    first = random.choice(first_names)
    last = random.choice(last_names)
    # Sometimes add middle name or extra part
    if random.random() < 0.4:
        middle = random.choice(["Jahan", "Binte", "Akter", "M", "Bin", ""])
        return f"{first} {middle} {last}".strip()
    return f"{first} {last}"

def random_phone():
    prefix = random.choice(phone_prefixes)
    rest = ''.join(random.choices(string.digits, k=8))
    # Format like your example: "015 05 040" or "017 62 031"
    return f"{prefix} {rest[:2]} {rest[2:5]}"

# Generate CSV content
header = '"id","name","phone"\n'

lines = [header]

for i in range(1, NUM_CONTACTS + 1):
    name = random_name()
    phone = random_phone()
    line = f'"{i}","{name}","{phone}"\n'
    lines.append(line)

# Write to file
output_file = "phonebook_sample.csv"

with open(output_file, "w", encoding="utf-8") as f:
    f.writelines(lines)

print(f"Generated file: {output_file}")
print(f"Total contacts: {NUM_CONTACTS}")
print("First few lines:")
print("".join(lines[:6]))  # Show first 5 contacts + header

fn tokens_of(type_name: &str) -> Vec<String> {
	let mut tokens = Vec::new();
	let mut word = String::new();
	for character in type_name.chars() {
		if character.is_alphanumeric() || character == '_' || character == '"' {
			word.push(character);
			continue;
		}
		if !word.is_empty() {
			tokens.push(std::mem::take(&mut word));
		}
		if !character.is_whitespace() {
			tokens.push(character.to_string());
		}
	}
	tokens.push(word);
	tokens.retain(|token| !token.is_empty());
	tokens
}

fn c_type(tokens: &mut std::iter::Peekable<std::vec::IntoIter<String>>) -> String {
	let token = tokens.next().unwrap();
	match token.as_str() {
		"*" => {
			let qualifier = tokens.next().unwrap();
			let pointee = c_type(tokens);
			if qualifier == "const" {
				format!("const {pointee}*")
			} else {
				format!("{pointee}*")
			}
		}
		"[" => {
			let element = c_type(tokens);
			while tokens.next().unwrap() != "]" {}
			format!("{element}*")
		}
		"Option" => {
			tokens.next();
			let function = c_type(tokens);
			tokens.next();
			function
		}
		"unsafe" => {
			while tokens.next().unwrap() != "(" {}
			let mut parameters = Vec::new();
			while tokens.next().unwrap() != ")" {
				tokens.next();
				parameters.push(c_type(tokens));
				tokens.next_if_eq(",");
			}
			let answer = if tokens.next_if_eq("-").is_some() {
				tokens.next();
				c_type(tokens)
			} else {
				String::from("void")
			};
			format!("{answer} (vehiqlabs_VCI_CALL*)({})", parameters.join(", "))
		}
		"u8" => String::from("uint8_t"),
		"u16" => String::from("uint16_t"),
		"u32" => String::from("uint32_t"),
		"u64" => String::from("uint64_t"),
		"i32" => String::from("int32_t"),
		"c_char" => String::from("char"),
		_ => token,
	}
}

pub fn c_type_of(type_name: &str) -> String {
	c_type(&mut tokens_of(type_name).into_iter().peekable())
}
